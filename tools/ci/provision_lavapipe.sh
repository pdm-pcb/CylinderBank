#!/usr/bin/env bash

set -euo pipefail

sudo apt-get update

sudo apt-get install -y --no-install-recommends \
    mesa-vulkan-drivers \
    vulkan-tools

icd=""

for candidate in \
    /usr/share/vulkan/icd.d/lvp_icd.json \
    /usr/share/vulkan/icd.d/lvp_icd.x86_64.json
do
    if [[ -f "${candidate}" ]]; then
        icd="${candidate}"
        break
    fi
done

if [[ -z "${icd}" ]]; then
    echo "ERROR: Lavapipe ICD manifest not found" >&2
    dpkg -L mesa-vulkan-drivers >&2
    exit 1
fi

echo "Lavapipe ICD manifest:"
cat "${icd}"

echo "Installed Mesa version:"
dpkg-query -W mesa-vulkan-drivers

echo "VK_DRIVER_FILES=${icd}" >> "${GITHUB_ENV}"