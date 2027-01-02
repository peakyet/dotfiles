#!/bin/sh
# One on-demand snapshot for the System Status popup.

# CPU %: sample /proc/stat over a quarter second.
cpu_sample() {
	read -r label user nice system idle iowait irq softirq rest < /proc/stat
	used=$(( user + system ))
	total=$(( used + nice + idle + iowait + irq + softirq ))
}
cpu_sample; u1=$used; t1=$total
sleep 0.25
cpu_sample
cpu_pct=$(( 100 * (used - u1) / (total - t1 + 1) ))

export LC_ALL=C

# Test fixtures can point these at temporary trees.
sysfs="${CONTROL_CENTER_SYSFS:-/sys}"
nvidia_proc="${CONTROL_CENTER_NVIDIA_PROC:-/proc/driver/nvidia}"
pci_ids="${CONTROL_CENTER_PCI_IDS:-/usr/share/hwdata/pci.ids}"

# Memory and swap from the same snapshot.
memory=$(free -h | awk '
	function units(value) { sub(/i$/, "iB", value); sub(/[A-Z]/, " &", value); return value }
	/^Mem:/ { mem = units($3) " / " units($2) }
	/^Swap:/ { swap = units($3) " / " units($2) }
	END { print (mem ? mem : "Unavailable"); print (swap ? swap : "Unavailable") }
')

# Usage for the filesystem containing Home.
disk=$(df -h --output=used,size,pcent -- "$HOME" | awk '
	function units(value) { if (!sub(/[KMGTPEZY]$/, " &iB", value)) value = value " B"; return value }
	NR==2 { print units($1) " / " units($2) " (" $3 ")" }
')

# CPU temperature: match the package sensor by name. The first
# thermal zone is INT3400, a fixed ~20°C dummy on Intel DPTF systems, and
# zone numbers/glob order are not stable across boots.
temp="Unavailable"
for zone in "$sysfs"/class/thermal/thermal_zone*; do
	read -r type 2>/dev/null < "$zone/type" || continue
	[ "$type" = "x86_pkg_temp" ] || continue
	read -r millideg 2>/dev/null < "$zone/temp" || continue
	[ "$millideg" -gt 0 ] 2>/dev/null || continue
	temp="$((millideg / 1000)) °C"
	break
done
if [ "$temp" = "Unavailable" ]; then
	for hw in "$sysfs"/class/hwmon/hwmon*; do
		read -r name 2>/dev/null < "$hw/name" || continue
		case "$name" in
		coretemp | k10temp | zenpower) ;;
		*) continue ;;
		esac
		read -r millideg 2>/dev/null < "$hw/temp1_input" || continue
		[ "$millideg" -gt 0 ] 2>/dev/null || continue
		temp="$((millideg / 1000)) °C"
		break
	done
fi

# GPU helpers. Discovery uses file reads only; the single nvidia-smi
# call is skipped while any NVIDIA GPU sleeps so telemetry cannot wake it.
gpu_sleeping() {
	_gpu_state=""
	if [ -r "$1/power/runtime_status" ]; then
		IFS= read -r _gpu_state < "$1/power/runtime_status" || _gpu_state=""
	fi
	case "$_gpu_state" in
		suspended | suspending) return 0 ;;
	esac
	_gpu_power=""
	if [ -r "$1/power_state" ]; then
		IFS= read -r _gpu_power < "$1/power_state" || _gpu_power=""
	fi
	case "$_gpu_power" in
		D1 | D2 | D3hot | D3cold) return 0 ;;
	esac
	return 1
}

read_number() {
	[ -r "$1" ] || return 0
	IFS= read -r _gpu_number < "$1" || return 0
	case "$_gpu_number" in
		'' | *[!0-9.]* | *.*.* | .*) return 0 ;;
	esac
	printf '%s' "$_gpu_number"
}

pci_device_name() {
	[ -r "$pci_ids" ] || return 0
	awk -v vid="${1#0x}" -v did="${2#0x}" '
		$1 == vid && $0 !~ /^[[:space:]]/ { vendor = 1; next }
		vendor && /^[^[:space:]]/ { exit }
		vendor && /^\t[^\t]/ && tolower($1) == tolower(did) {
			sub(/^\t[[:space:]]*[^[:space:]]+[[:space:]]+/, "")
			print
			exit
		}
	' "$pci_ids"
}

sanitize() {
	printf '%s' "$1" | tr '\t\r\n' '   '
}

# Count DRM display devices and decide whether nvidia-smi may run at all.
gpu_total=0
nvidia_total=0
nvidia_awake=1
for card in "$sysfs"/class/drm/card*; do
	[ -r "$card/device/vendor" ] || continue
	class=$(cat "$card/device/class" 2>/dev/null) || continue
	case "$class" in
		0x03*) ;;
		*) continue ;;
	esac
	gpu_total=$((gpu_total + 1))
	vendor=$(cat "$card/device/vendor" 2>/dev/null)
	if [ "$vendor" = "0x10de" ]; then
		nvidia_total=$((nvidia_total + 1))
		if gpu_sleeping "$card/device"; then
			nvidia_awake=0
		fi
	fi
done

# Sample NVIDIA metrics once, only when every NVIDIA GPU is awake.
nvidia_metrics_data=""
if [ "$nvidia_total" -gt 0 ] && [ "$nvidia_awake" -eq 1 ] && command -v nvidia-smi >/dev/null 2>&1; then
	nvidia_metrics_data=$(timeout 2 nvidia-smi --query-gpu=pci.bus_id,utilization.gpu,temperature.gpu,memory.used,memory.total --format=csv,noheader,nounits 2>/dev/null | awk -F',' '
		function clean(value) {
			sub(/^[ \t]+/, "", value)
			sub(/[ \t]+$/, "", value)
			return value
		}
		function number(value) { return value ~ /^[0-9]+(\.[0-9]+)?$/ }
		function memory(used, total) {
			used += 0; total += 0
			if (total >= 1024) return sprintf("%.1f / %.1f GiB", used / 1024, total / 1024)
			return sprintf("%.0f / %.0f MiB", used, total)
		}
		{
			bus = clean($1)
			if (substr(bus, 1, 9) == "00000000:") bus = "0000:" substr(bus, 10)
			usage = clean($2)
			temperature = clean($3)
			used = clean($4)
			total = clean($5)
			usage_out = ""
			if (number(usage) && usage + 0 >= 0 && usage + 0 <= 100) usage_out = sprintf("%.0f%%", usage + 0)
			temperature_out = ""
			if (number(temperature) && temperature + 0 > 0) temperature_out = sprintf("%.0f °C", temperature + 0)
			memory_out = ""
			if (number(used) && number(total) && used + 0 >= 0 && total + 0 > 0) memory_out = memory(used, total)
			printf "%s|%s|%s|%s\n", bus, usage_out, temperature_out, memory_out
		}
	')
fi

nvidia_metrics_for() {
	[ -n "$nvidia_metrics_data" ] || return 0
	printf '%s\n' "$nvidia_metrics_data" | while IFS='|' read -r bus usage temperature memory; do
		if [ "$bus" = "$1" ]; then
			printf '%s|%s|%s' "$usage" "$temperature" "$memory"
			break
		fi
	done
}

# One line per popup value, in display order, then one line per GPU:
# gpu<TAB>label<TAB>model<TAB>usage<TAB>temperature<TAB>memory<TAB>state
printf '%s\n' "${cpu_pct}%" "$memory" "$disk" "$temp"

gpu_index=0
for card in "$sysfs"/class/drm/card*; do
	dev="$card/device"
	[ -r "$dev/vendor" ] || continue
	class=$(cat "$dev/class" 2>/dev/null) || continue
	case "$class" in
		0x03*) ;;
		*) continue ;;
	esac
	gpu_index=$((gpu_index + 1))
	vendor=$(cat "$dev/vendor" 2>/dev/null)
	device=$(cat "$dev/device" 2>/dev/null)
	slot=$(basename "$(readlink -f "$dev")")
	if [ "$gpu_total" -gt 1 ]; then
		label="GPU $gpu_index"
	else
		label="GPU"
	fi
	usage=""
	gpu_temp=""
	gpu_memory=""
	state="active"

	if gpu_sleeping "$dev"; then
		state="suspended"
	else
		busy=$(read_number "$dev/gpu_busy_percent")
		if [ -n "$busy" ]; then
			usage=$(awk -v value="$busy" 'BEGIN { if (value + 0 >= 0 && value + 0 <= 100) printf "%.0f%%", value + 0 }')
		fi
		for hw in "$dev"/hwmon/hwmon*; do
			millideg=$(read_number "$hw/temp1_input")
			[ -n "$millideg" ] || continue
			gpu_temp=$(awk -v value="$millideg" 'BEGIN { if (value + 0 > 0) printf "%.0f °C", value / 1000 }')
			[ -n "$gpu_temp" ] && break
		done
		vram_used=$(read_number "$dev/mem_info_vram_used")
		vram_total=$(read_number "$dev/mem_info_vram_total")
		if [ -n "$vram_used" ] && [ -n "$vram_total" ]; then
			gpu_memory=$(awk -v used="$vram_used" -v total="$vram_total" 'BEGIN {
				used += 0; total += 0
				if (used >= 0 && total > 0) {
					if (total >= 1073741824) printf "%.1f / %.1f GiB", used / 1073741824, total / 1073741824
					else printf "%.0f / %.0f MiB", used / 1048576, total / 1048576
				}
			}')
		fi
		if [ "$vendor" = "0x10de" ]; then
			metrics=$(nvidia_metrics_for "$slot")
			if [ -n "$metrics" ]; then
				nv_usage=${metrics%%|*}
				nv_rest=${metrics#*|}
				nv_temp=${nv_rest%%|*}
				nv_memory=${nv_rest#*|}
				[ -n "$nv_usage" ] && usage=$nv_usage
				[ -n "$nv_temp" ] && gpu_temp=$nv_temp
				[ -n "$nv_memory" ] && gpu_memory=$nv_memory
			fi
		fi
	fi

	model=""
	if [ "$vendor" = "0x10de" ]; then
		info="$nvidia_proc/gpus/$slot/information"
		if [ -r "$info" ]; then
			model=$(awk '/^Model:/ { sub(/^Model:[[:space:]]*/, ""); print; exit }' "$info")
		fi
	fi
	if [ -z "$model" ]; then
		model=$(pci_device_name "$vendor" "$device")
	fi
	brand=""
	case "$vendor" in
		0x10de) brand="NVIDIA" ;;
		0x1002) brand="AMD" ;;
		0x8086) brand="Intel" ;;
	esac
	if [ -z "$model" ]; then
		if [ -n "$brand" ]; then
			model="$brand GPU"
		else
			model="GPU ${vendor#0x}:${device#0x}"
		fi
	elif [ -n "$brand" ]; then
		case "$model" in
			*"$brand"*) ;;
			*) model="$brand $model" ;;
		esac
	fi

	printf 'gpu\t%s\t%s\t%s\t%s\t%s\t%s\n' \
		"$label" "$(sanitize "$model")" "$usage" "$gpu_temp" "$gpu_memory" "$state"
done
