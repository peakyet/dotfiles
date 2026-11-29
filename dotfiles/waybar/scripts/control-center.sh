#!/bin/sh
# Sample CPU for Waybar's icon; collect the other stats only for the popup.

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

if [ "${1:-}" != snapshot ]; then
	if [ "$cpu_pct" -ge 80 ]; then
		colour='#D70015'
	elif [ "$cpu_pct" -ge 50 ]; then
		colour='#C93400'
	else
		colour='#248A3D'
	fi
	printf "{\"text\":\"<span foreground='%s'></span>\"}\n" "$colour"
	exit
fi

export LC_ALL=C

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
for zone in /sys/class/thermal/thermal_zone*; do
	read -r type 2>/dev/null < "$zone/type" || continue
	[ "$type" = "x86_pkg_temp" ] || continue
	read -r millideg 2>/dev/null < "$zone/temp" || continue
	[ "$millideg" -gt 0 ] 2>/dev/null || continue
	temp="$((millideg / 1000)) °C"
	break
done
if [ "$temp" = "Unavailable" ]; then
	for hw in /sys/class/hwmon/hwmon*; do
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

# One line per popup value, in display order.
printf '%s\n' "${cpu_pct}%" "$memory" "$disk" "$temp"
