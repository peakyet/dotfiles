"""Contract checks for the System Status snapshot: python -B -m unittest discover -s dotfiles/waybar/tests."""

import os
import subprocess
import tempfile
import unittest
from pathlib import Path

SCRIPT = Path(__file__).parents[1] / "scripts" / "control-center.sh"

GPU_FIELDS = ("tag", "label", "model", "usage", "temperature", "memory", "state")


class ControlCenterSnapshotTests(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        self.sysfs = self.root / "sys"
        self.proc = self.root / "nvidia-proc"
        self.pci_ids = self.root / "pci.ids"
        self.smi_output = self.root / "nvidia-smi.out"
        self.smi_log = self.root / "nvidia-smi.calls"
        self.smi_exit = 0
        (self.sysfs / "class" / "drm").mkdir(parents=True)
        (self.sysfs / "class" / "hwmon").mkdir(parents=True)
        self.pci_ids.write_text(
            "# fixture pci ids\n"
            "10de  NVIDIA Corporation\n"
            "\t2560  GA106M [GeForce RTX 3060 Mobile / Max-Q]\n"
            "\t2684  AD104M [GeForce RTX 4080 Max-Q / Mobile]\n"
            "1002  Advanced Micro Devices, Inc. [AMD/ATI]\n"
            "\t73df  Navi 22 [Radeon RX 6700/6700 XT/6700 GRE]\n"
            "8086  Intel Corporation\n"
            "\t9a60  11th Gen Core Processor H GT1 [UHD Graphics]\n"
        )
        self.smi_output.write_text("")
        bin_dir = self.root / "bin"
        bin_dir.mkdir()
        nvidia_smi = bin_dir / "nvidia-smi"
        nvidia_smi.write_text(
            "#!/bin/sh\n"
            'printf "%s\\n" "$*" >> "$FAKE_SMI_LOG"\n'
            '[ "${FAKE_SMI_EXIT:-0}" -eq 0 ] || exit "$FAKE_SMI_EXIT"\n'
            'cat "$FAKE_SMI_OUTPUT"\n'
        )
        nvidia_smi.chmod(0o755)
        self.env = os.environ.copy()
        self.env.update(
            PATH=f"{bin_dir}:{os.environ['PATH']}",
            CONTROL_CENTER_SYSFS=str(self.sysfs),
            CONTROL_CENTER_NVIDIA_PROC=str(self.proc),
            CONTROL_CENTER_PCI_IDS=str(self.pci_ids),
            FAKE_SMI_LOG=str(self.smi_log),
            FAKE_SMI_OUTPUT=str(self.smi_output),
            FAKE_SMI_EXIT=str(self.smi_exit),
        )

    def add_gpu(self, card, slot, vendor, device, *, runtime_status="active", power_state="D0"):
        pci_device = self.sysfs / "devices" / slot
        pci_device.mkdir(parents=True)
        (pci_device / "vendor").write_text(f"{vendor}\n")
        (pci_device / "device").write_text(f"{device}\n")
        (pci_device / "class").write_text("0x030000\n")
        if runtime_status is not None:
            (pci_device / "power").mkdir()
            (pci_device / "power" / "runtime_status").write_text(f"{runtime_status}\n")
        if power_state is not None:
            (pci_device / "power_state").write_text(f"{power_state}\n")
        card_dir = self.sysfs / "class" / "drm" / card
        card_dir.mkdir(parents=True)
        (card_dir / "device").symlink_to(pci_device)
        return pci_device

    def add_nvidia_model(self, slot, model):
        info = self.proc / "gpus" / slot / "information"
        info.parent.mkdir(parents=True, exist_ok=True)
        info.write_text(f"Model: \t\t {model}\nBus Location: \t {slot}\n")

    def add_hwmon_temp(self, pci_device, millideg, name="amdgpu"):
        hwmon = pci_device / "hwmon" / "hwmon0"
        hwmon.mkdir(parents=True)
        (hwmon / "name").write_text(f"{name}\n")
        (hwmon / "temp1_input").write_text(f"{millideg}\n")

    def add_cpu_temp(self, millideg, name="coretemp"):
        hwmon = self.sysfs / "class" / "hwmon" / "hwmon0"
        hwmon.mkdir(parents=True)
        (hwmon / "name").write_text(f"{name}\n")
        (hwmon / "temp1_input").write_text(f"{millideg}\n")

    def snapshot(self):
        result = subprocess.run(
            ["sh", str(SCRIPT)],
            env=self.env,
            capture_output=True,
            text=True,
            timeout=10,
            check=True,
        )
        lines = result.stdout.splitlines()
        self.assertGreaterEqual(len(lines), 5, result.stderr)
        gpus = []
        for line in lines[5:]:
            fields = line.split("\t")
            self.assertEqual(fields[0], "gpu", line)
            self.assertEqual(len(fields), len(GPU_FIELDS), line)
            gpus.append(dict(zip(GPU_FIELDS, fields)))
        calls = self.smi_log.read_text().splitlines() if self.smi_log.exists() else []
        return lines[:5], gpus, calls

    def assert_base_metrics(self, base, cpu_temperature="Unavailable"):
        self.assertRegex(base[0], r"^\d+%$")
        self.assertRegex(base[1], r" / .*iB$")
        self.assertRegex(base[2], r" / .*iB$")
        self.assertRegex(base[3], r" / .*iB \(\d+%\)$")
        self.assertEqual(base[4], cpu_temperature)

    def test_existing_metrics_and_active_nvidia_reading(self):
        self.add_cpu_temp(72000)
        gpu = self.add_gpu("card0", "0000:01:00.0", "0x10de", "0x2560")
        self.add_nvidia_model("0000:01:00.0", "NVIDIA GeForce RTX 3060 Laptop GPU")
        self.smi_output.write_text("00000000:01:00.0, 22, 44.75, 3209, 6144\n")

        base, gpus, calls = self.snapshot()

        self.assert_base_metrics(base, "72 °C")
        self.assertEqual(
            gpus,
            [
                {
                    "tag": "gpu",
                    "label": "GPU",
                    "model": "NVIDIA GeForce RTX 3060 Laptop GPU",
                    "usage": "22%",
                    "temperature": "45 °C",
                    "memory": "3.1 / 6.0 GiB",
                    "state": "active",
                }
            ],
        )
        self.assertEqual(len(calls), 1)
        self.assertIn("--query-gpu=pci.bus_id,utilization.gpu,temperature.gpu,memory.used,memory.total", calls[0])
        self.assertIn("--format=csv,noheader,nounits", calls[0])
        self.assertTrue(gpu.exists())

    def test_unavailable_nvidia_readings_stay_blank(self):
        self.add_gpu("card0", "0000:01:00.0", "0x10de", "0x2560")
        self.add_nvidia_model("0000:01:00.0", "NVIDIA GeForce RTX 3060 Laptop GPU")
        self.smi_output.write_text("00000000:01:00.0, [N/A], [Not Supported], [N/A], [N/A]\n")

        base, gpus, calls = self.snapshot()

        self.assert_base_metrics(base)
        self.assertEqual(gpus[0]["usage"], "")
        self.assertEqual(gpus[0]["temperature"], "")
        self.assertEqual(gpus[0]["memory"], "")
        self.assertEqual(gpus[0]["state"], "active")
        self.assertEqual(len(calls), 1)

    def test_zero_usage_and_small_vram_are_valid_values(self):
        self.add_gpu("card0", "0000:01:00.0", "0x10de", "0x2560")
        self.add_nvidia_model("0000:01:00.0", "NVIDIA GeForce RTX 3060 Laptop GPU")
        self.smi_output.write_text("00000000:01:00.0, 0, 38.4, 0, 512\n")

        _, gpus, _ = self.snapshot()

        self.assertEqual(gpus[0]["usage"], "0%")
        self.assertEqual(gpus[0]["temperature"], "38 °C")
        self.assertEqual(gpus[0]["memory"], "0 / 512 MiB")

    def test_suspended_nvidia_skips_smi_and_reports_model(self):
        gpu = self.add_gpu("card0", "0000:01:00.0", "0x10de", "0x2560", runtime_status="suspended", power_state="D3cold")
        self.add_nvidia_model("0000:01:00.0", "NVIDIA GeForce RTX 3060 Laptop GPU")
        (gpu / "gpu_busy_percent").write_text("99\n")
        (gpu / "mem_info_vram_total").write_text("6144\n")
        self.add_hwmon_temp(gpu, 99000, "nvidia")
        self.smi_output.write_text("00000000:01:00.0, 22, 44, 3209, 6144\n")

        base, gpus, calls = self.snapshot()

        self.assert_base_metrics(base)
        self.assertEqual(calls, [])
        self.assertEqual(
            gpus,
            [
                {
                    "tag": "gpu",
                    "label": "GPU",
                    "model": "NVIDIA GeForce RTX 3060 Laptop GPU",
                    "usage": "",
                    "temperature": "",
                    "memory": "",
                    "state": "suspended",
                }
            ],
        )

    def test_d3cold_without_runtime_status_is_suspended(self):
        self.add_gpu("card0", "0000:01:00.0", "0x10de", "0x2560", runtime_status=None, power_state="D3cold")
        self.add_nvidia_model("0000:01:00.0", "NVIDIA GeForce RTX 3060 Laptop GPU")
        self.smi_output.write_text("00000000:01:00.0, 22, 44, 3209, 6144\n")

        _, gpus, calls = self.snapshot()

        self.assertEqual(gpus[0]["state"], "suspended")
        self.assertEqual(calls, [])

    def test_hybrid_gpus_sleeping_discrete_is_not_probed(self):
        intel = self.add_gpu("card0", "0000:00:02.0", "0x8086", "0x9a60")
        (intel / "gpu_busy_percent").write_text("12\n")
        self.add_hwmon_temp(intel, 41000, "i915")
        self.add_gpu("card1", "0000:01:00.0", "0x10de", "0x2560", runtime_status="suspended")
        self.add_nvidia_model("0000:01:00.0", "NVIDIA GeForce RTX 3060 Laptop GPU")
        self.smi_output.write_text("00000000:01:00.0, 22, 44, 3209, 6144\n")

        _, gpus, calls = self.snapshot()

        self.assertEqual(calls, [])
        self.assertEqual(
            gpus,
            [
                {
                    "tag": "gpu",
                    "label": "GPU 1",
                    "model": "Intel 11th Gen Core Processor H GT1 [UHD Graphics]",
                    "usage": "12%",
                    "temperature": "41 °C",
                    "memory": "",
                    "state": "active",
                },
                {
                    "tag": "gpu",
                    "label": "GPU 2",
                    "model": "NVIDIA GeForce RTX 3060 Laptop GPU",
                    "usage": "",
                    "temperature": "",
                    "memory": "",
                    "state": "suspended",
                },
            ],
        )

    def test_amd_sysfs_metrics_without_nvidia_smi(self):
        gpu = self.add_gpu("card0", "0000:03:00.0", "0x1002", "0x73df")
        (gpu / "gpu_busy_percent").write_text("37\n")
        (gpu / "mem_info_vram_used").write_text("4294967296\n")
        (gpu / "mem_info_vram_total").write_text("8589934592\n")
        self.add_hwmon_temp(gpu, 63000, "amdgpu")

        _, gpus, calls = self.snapshot()

        self.assertEqual(calls, [])
        self.assertEqual(
            gpus,
            [
                {
                    "tag": "gpu",
                    "label": "GPU",
                    "model": "AMD Navi 22 [Radeon RX 6700/6700 XT/6700 GRE]",
                    "usage": "37%",
                    "temperature": "63 °C",
                    "memory": "4.0 / 8.0 GiB",
                    "state": "active",
                }
            ],
        )

    def test_multiple_active_nvidia_gpus_map_by_bus_and_query_once(self):
        self.add_gpu("card0", "0000:01:00.0", "0x10de", "0x2560")
        self.add_nvidia_model("0000:01:00.0", "NVIDIA GeForce RTX 3060 Laptop GPU")
        self.add_gpu("card1", "0000:02:00.0", "0x10de", "0x2684")
        self.add_nvidia_model("0000:02:00.0", "NVIDIA GeForce RTX 4080 Laptop GPU")
        self.smi_output.write_text(
            "00000000:02:00.0, 71, 67.6, 5120, 12288\n"
            "00000000:01:00.0, 9, 48.2, 1024, 6144\n"
        )

        _, gpus, calls = self.snapshot()

        self.assertEqual(len(calls), 1)
        self.assertEqual(gpus[0]["label"], "GPU 1")
        self.assertEqual(gpus[0]["usage"], "9%")
        self.assertEqual(gpus[0]["temperature"], "48 °C")
        self.assertEqual(gpus[0]["memory"], "1.0 / 6.0 GiB")
        self.assertEqual(gpus[1]["label"], "GPU 2")
        self.assertEqual(gpus[1]["usage"], "71%")
        self.assertEqual(gpus[1]["temperature"], "68 °C")
        self.assertEqual(gpus[1]["memory"], "5.0 / 12.0 GiB")

    def test_any_sleeping_nvidia_gpu_skips_smi_for_all(self):
        self.add_gpu("card0", "0000:01:00.0", "0x10de", "0x2560")
        self.add_nvidia_model("0000:01:00.0", "NVIDIA GeForce RTX 3060 Laptop GPU")
        self.add_gpu("card1", "0000:02:00.0", "0x10de", "0x2684", runtime_status="suspended")
        self.add_nvidia_model("0000:02:00.0", "NVIDIA GeForce RTX 4080 Laptop GPU")
        self.smi_output.write_text("00000000:01:00.0, 22, 44, 3209, 6144\n")

        _, gpus, calls = self.snapshot()

        self.assertEqual(calls, [])
        self.assertEqual(gpus[0]["state"], "active")
        self.assertEqual(gpus[0]["usage"], "")
        self.assertEqual(gpus[1]["state"], "suspended")

    def test_nvidia_smi_failure_uses_pci_name_fallback(self):
        self.add_gpu("card0", "0000:01:00.0", "0x10de", "0x2560")
        self.smi_exit = 9
        self.env["FAKE_SMI_EXIT"] = "9"
        self.smi_output.write_text("00000000:01:00.0, 22, 44, 3209, 6144\n")

        _, gpus, calls = self.snapshot()

        self.assertEqual(len(calls), 1)
        self.assertEqual(gpus[0]["model"], "NVIDIA GA106M [GeForce RTX 3060 Mobile / Max-Q]")
        self.assertEqual(gpus[0]["usage"], "")
        self.assertEqual(gpus[0]["temperature"], "")
        self.assertEqual(gpus[0]["memory"], "")
        self.assertEqual(gpus[0]["state"], "active")

    def test_invalid_sysfs_readings_become_unavailable(self):
        gpu = self.add_gpu("card0", "0000:03:00.0", "0x1002", "0x73df")
        (gpu / "gpu_busy_percent").write_text("150\n")
        (gpu / "mem_info_vram_used").write_text("123\n")
        (gpu / "mem_info_vram_total").write_text("0\n")
        self.add_hwmon_temp(gpu, 0, "amdgpu")

        _, gpus, calls = self.snapshot()

        self.assertEqual(calls, [])
        self.assertEqual(gpus[0]["model"], "AMD Navi 22 [Radeon RX 6700/6700 XT/6700 GRE]")
        self.assertEqual(gpus[0]["usage"], "")
        self.assertEqual(gpus[0]["temperature"], "")
        self.assertEqual(gpus[0]["memory"], "")

    def test_no_gpu_detected_emits_only_base_lines(self):
        _, gpus, calls = self.snapshot()

        self.assertEqual(gpus, [])
        self.assertEqual(calls, [])


if __name__ == "__main__":
    unittest.main()
