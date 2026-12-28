// SPDX-License-Identifier: GPL-3.0-only
#pragma once

// Keep pending travel for repeated steps, but let a reversal start at the viewport.
constexpr bool ShuCancelTravel(int visible, int target, bool down) {
    return down ? target < visible : target > visible;
}
