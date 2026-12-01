/*
 * va_drm_utils.c - VA/DRM Utilities
 *
 * Copyright (c) 2012 Intel Corporation. All Rights Reserved.
 * Copyright (c) 2023 Emil Velikov
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the
 * "Software"), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sub license, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to
 * the following conditions:
 *
 * The above copyright notice and this permission notice (including the
 * next paragraph) shall be included in all copies or substantial portions
 * of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
 * OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT.
 * IN NO EVENT SHALL INTEL AND/OR ITS SUPPLIERS BE LIABLE FOR
 * ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
 * TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
 * SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

#include "sysdeps.h"
#include <xf86drm.h>
#include <sys/stat.h>
#include <sys/utsname.h>
#include "va_drm_utils.h"
#include "va_drmcommon.h"

#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]))

static char *
va_DRM_GetDrmDriverName(int fd)
{
    drmVersionPtr drm_version = drmGetVersion(fd);
    char *driver_name;

    if (!drm_version)
        return NULL;

    driver_name = strdup(drm_version->name);
    drmFreeVersion(drm_version);

    return driver_name;
}

#if defined(__HAIKU__)
/* air/OS: i965 (intel-vaapi-driver) is the VA driver of the Intel GPUs it
 * knows, which reach up to Gen 9 (Kaby Lake, Coffee Lake, Gemini Lake), and
 * iHD (media-driver) the one of all later ones (Ice Lake, Tiger Lake, Alder
 * Lake ...). Linux's order for i915, iHD before i965, would take Gen 9 GPUs
 * from i965 too. These are the PCI device IDs of i965's src/i965_pciids.h
 * (the project is discontinued: the list will not grow), sorted. */
static const uint16_t va_i965_device_ids[] = {
    0x0042, 0x0046, 0x0102, 0x0106, 0x010a, 0x0112, 0x0116, 0x0122, 0x0126,
    0x0152, 0x0155, 0x0156, 0x0157, 0x015a, 0x0162, 0x0166, 0x016a, 0x0402,
    0x0406, 0x040a, 0x040b, 0x040e, 0x0412, 0x0416, 0x041a, 0x041b, 0x041e,
    0x0422, 0x0426, 0x042a, 0x042b, 0x042e, 0x0a02, 0x0a06, 0x0a0a, 0x0a0b,
    0x0a0e, 0x0a12, 0x0a16, 0x0a1a, 0x0a1b, 0x0a1e, 0x0a22, 0x0a26, 0x0a2a,
    0x0a2b, 0x0a2e, 0x0a84, 0x0c02, 0x0c06, 0x0c0a, 0x0c0b, 0x0c0e, 0x0c12,
    0x0c16, 0x0c1a, 0x0c1b, 0x0c1e, 0x0c22, 0x0c26, 0x0c2a, 0x0c2b, 0x0c2e,
    0x0d02, 0x0d06, 0x0d0a, 0x0d0b, 0x0d0e, 0x0d12, 0x0d16, 0x0d1a, 0x0d1b,
    0x0d1e, 0x0d22, 0x0d26, 0x0d2a, 0x0d2b, 0x0d2e, 0x0f31, 0x0f32, 0x0f33,
    0x1602, 0x1606, 0x160a, 0x160b, 0x160d, 0x160e, 0x1612, 0x1616, 0x161a,
    0x161b, 0x161d, 0x161e, 0x1622, 0x1626, 0x162a, 0x162b, 0x162d, 0x162e,
    0x1902, 0x1906, 0x190a, 0x190b, 0x190e, 0x1912, 0x1913, 0x1915, 0x1916,
    0x1917, 0x191a, 0x191b, 0x191d, 0x191e, 0x1921, 0x1923, 0x1926, 0x1927,
    0x192a, 0x192b, 0x192d, 0x1932, 0x193a, 0x193b, 0x193d, 0x1a84, 0x1a85,
    0x22b0, 0x22b1, 0x22b2, 0x22b3, 0x2a42, 0x2e02, 0x2e12, 0x2e22, 0x2e32,
    0x2e42, 0x2e92, 0x3184, 0x3185, 0x3e90, 0x3e91, 0x3e92, 0x3e93, 0x3e94,
    0x3e96, 0x3e98, 0x3e99, 0x3e9a, 0x3e9b, 0x3ea0, 0x3ea1, 0x3ea2, 0x3ea3,
    0x3ea4, 0x3ea5, 0x3ea6, 0x3ea7, 0x3ea8, 0x3ea9, 0x5902, 0x5906, 0x5908,
    0x590a, 0x590b, 0x590e, 0x5912, 0x5913, 0x5915, 0x5916, 0x5917, 0x591a,
    0x591b, 0x591c, 0x591d, 0x591e, 0x5921, 0x5923, 0x5926, 0x5927, 0x593b,
    0x5a40, 0x5a41, 0x5a42, 0x5a44, 0x5a45, 0x5a49, 0x5a4a, 0x5a50, 0x5a51,
    0x5a52, 0x5a54, 0x5a55, 0x5a59, 0x5a5a, 0x5a5c, 0x5a84, 0x5a85, 0x87c0
};

static int
va_DRM_CompareDeviceIds(const void *a, const void *b)
{
    return (int)*(const uint16_t *)a - (int)*(const uint16_t *)b;
}

/* Whether i965 drives the Intel GPU of this DRM file */
static int
va_DRM_IsI965Device(int fd)
{
    drmDevicePtr device;
    int found = 0;

    if (drmGetDevice2(fd, 0, &device) != 0)
        return 0;
    if (device->bustype == DRM_BUS_PCI && device->deviceinfo.pci != NULL
        && device->deviceinfo.pci->vendor_id == 0x8086) {
        uint16_t id = device->deviceinfo.pci->device_id;
        found = bsearch(&id, va_i965_device_ids, ARRAY_SIZE(va_i965_device_ids),
                        sizeof(va_i965_device_ids[0]), va_DRM_CompareDeviceIds) != NULL;
    }
    drmFreeDevice(&device);
    return found;
}
#endif

/* Returns the VA driver names and how many they are, for the active display */
VAStatus
VA_DRM_GetDriverNames(VADriverContextP ctx, char **drivers, unsigned *num_drivers)
{
#define MAX_NAMES 2 // Adjust if needed

    static const struct {
        const char * const drm_driver;
        const char * const va_driver[MAX_NAMES];
    } map[] = {
        { "xe",         { "iHD"              } },
        { "i915",       { "iHD", "i965"      } }, // Intel Media and OTC GenX
        { "pvrsrvkm",   { "pvr"              } }, // Intel UMG PVR
        { "radeon",     { "r600", "radeonsi" } }, // Mesa Gallium
        { "amdgpu",     { "radeonsi"         } }, // Mesa Gallium
        { "WSL",        { "d3d12"            } }, // Mesa Gallium
        { "nvidia-drm", { "nvidia"           } }, // Unofficial NVIDIA
    };

    const struct drm_state * const drm_state = ctx->drm_state;
    char *drm_driver;
    unsigned count = 0;

    if (!drm_state || drm_state->fd < 0)
        return VA_STATUS_ERROR_INVALID_DISPLAY;

    drm_driver = va_DRM_GetDrmDriverName(drm_state->fd);
    if (!drm_driver)
        return VA_STATUS_ERROR_UNKNOWN;

    /* Map vgem to WSL2 for Windows subsystem for linux */
    struct utsname sysinfo = {};
    if (!strncmp(drm_driver, "vgem", 4) && uname(&sysinfo) >= 0 &&
        strstr(sysinfo.release, "WSL")) {
        free(drm_driver);
        drm_driver = strdup("WSL");
        if (!drm_driver)
            return VA_STATUS_ERROR_UNKNOWN;
    }

    for (unsigned i = 0; i < ARRAY_SIZE(map); i++) {
        if (strcmp(map[i].drm_driver, drm_driver) == 0) {
            const char * const *va_drivers = map[i].va_driver;
#if defined(__HAIKU__)
            static const char * const i965_first[MAX_NAMES] = { "i965", "iHD" };
            if (strcmp(drm_driver, "i915") == 0 && va_DRM_IsI965Device(drm_state->fd))
                va_drivers = i965_first;
#endif
            for (; count < MAX_NAMES && va_drivers[count] && count < *num_drivers; count++)
                drivers[count] = strdup(va_drivers[count]);

            break;
        }
    }

    /* Fallback to the drm driver, if there's no va equivalent in the map. */
    if (!count) {
        drivers[count] = drm_driver;
        count++;
    } else {
        free(drm_driver);
    }

    *num_drivers = count;

    return VA_STATUS_SUCCESS;
}
