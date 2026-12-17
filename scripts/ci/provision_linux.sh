#!/usr/bin/env bash

set -euo pipefail

sdk_version="1.4.363.1"
sdk_sha256="b7867d8ca658563813af666f34b93db87f1b1c7d9d69d97e924c210c7ba33eb8"

sdk_root="${RUNNER_TEMP}/vulkan-sdk"

cache_dir="${GITHUB_WORKSPACE}/build/ci-downloads/vulkan-sdk"
archive="${cache_dir}/vulkan_sdk.tar.xz"

mkdir -p "${sdk_root}" "${cache_dir}"

if [[ ! -f "${archive}" ]]; then
    echo "Downloading Vulkan SDK ${sdk_version}"

    curl \
        --fail \
        --location \
        --retry 3 \
        --output "${archive}" \
        "https://sdk.lunarg.com/sdk/download/${sdk_version}/linux/vulkan_sdk.tar.xz"
else
    echo "Using cached Vulkan SDK ${sdk_version}"
fi

printf '%s  %s\n' "${sdk_sha256}" "${archive}" | sha256sum --check -

tar -xf "${archive}" -C "${sdk_root}"

sdk_dir="${sdk_root}/${sdk_version}/x86_64"

test -f "${sdk_dir}/include/vulkan/vulkan.hpp"

# Accommodate both newer and older SDK loader layouts.
loader_dir="${sdk_dir}/lib/VulkanLoader/lib"

if [[ ! -f "${loader_dir}/libvulkan.so" ]]; then
    loader_dir="${sdk_dir}/lib"
fi

test -f "${loader_dir}/libvulkan.so"

layer_dir="${sdk_dir}/share/vulkan/explicit_layer.d"

test -f "${layer_dir}/VkLayer_khronos_validation.json"

{
    echo "VULKAN_SDK=${sdk_dir}"
    echo "VULKAN_LOADER_LIBRARY=${loader_dir}/libvulkan.so"
    echo "LD_LIBRARY_PATH=${loader_dir}:${sdk_dir}/lib${LD_LIBRARY_PATH:+:${LD_LIBRARY_PATH}}"
    echo "VK_LAYER_PATH=${layer_dir}"
} >> "${GITHUB_ENV}"

echo "${sdk_dir}/bin" >> "${GITHUB_PATH}"

echo "Vulkan SDK provisioned: ${sdk_version}"