#!/usr/bin/env bash

set -euo pipefail

sudo apt-get update

sudo apt-get install -y --no-install-recommends \
    mesa-vulkan-drivers \
    vulkan-tools

icd="/usr/share/vulkan/icd.d/lvp_icd.x86_64.json"

test -f "${icd}"

echo "Lavapipe ICD manifest:"
cat "${icd}"

echo "Installed Mesa version:"
dpkg-query -W mesa-vulkan-drivers

echo "VK_DRIVER_FILES=${icd}" >> "${GITHUB_ENV}"