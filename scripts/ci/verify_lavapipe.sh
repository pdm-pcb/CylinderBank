#!/usr/bin/env bash

set -euo pipefail

: "${VULKAN_SDK:?VULKAN_SDK must be set}"
: "${VK_DRIVER_FILES:?VK_DRIVER_FILES must be set}"
: "${VK_LAYER_PATH:?VK_LAYER_PATH must be set}"

test -f "${VK_DRIVER_FILES}"
test -f "${VK_LAYER_PATH}/VkLayer_khronos_validation.json"

echo "Vulkan SDK: ${VULKAN_SDK}"
echo "Vulkan ICD: ${VK_DRIVER_FILES}"
echo "Vulkan layer path: ${VK_LAYER_PATH}"

"${VULKAN_SDK}/bin/vulkaninfo" --summary \
    | tee "${RUNNER_TEMP}/vulkaninfo-summary.txt"

python3 - "${RUNNER_TEMP}/vulkaninfo-summary.txt" <<'PY'
import re
import sys
from pathlib import Path

summary = Path(sys.argv[1]).read_text()

def require(condition, message):
    if not condition:
        raise SystemExit(message)

instance_version = re.search(
    r"Vulkan Instance Version:\s*(\d+)\.(\d+)",
    summary,
)

device_versions = re.findall(
    r"^\s*apiVersion\s*=\s*(\d+)\.(\d+)",
    summary,
    re.MULTILINE,
)

device_types = re.findall(
    r"^\s*deviceType\s*=\s*(\S+)",
    summary,
    re.MULTILINE,
)

driver_ids = re.findall(
    r"^\s*driverID\s*=\s*(\S+)",
    summary,
    re.MULTILINE,
)

require(
    instance_version is not None
    and tuple(map(int, instance_version.groups())) >= (1, 3),
    "Vulkan 1.3 instance support is required",
)

require(
    len(device_versions) == 1
    and tuple(map(int, device_versions[0])) >= (1, 3),
    "Expected one Vulkan 1.3-compatible device",
)

require(
    device_types == ["PHYSICAL_DEVICE_TYPE_CPU"],
    "Expected exactly one CPU Vulkan device",
)

require(
    driver_ids == ["DRIVER_ID_MESA_LLVMPIPE"],
    "Expected the Mesa software Vulkan driver",
)

require(
    re.search(r"^\s*VK_LAYER_KHRONOS_validation\b",
              summary, re.MULTILINE) is not None,
    "Khronos validation layer is unavailable",
)

print("Software Vulkan environment verified")
PY