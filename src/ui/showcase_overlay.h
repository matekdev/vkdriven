#pragma once

#include <cstddef>
#include <cstdint>

class ViewportTarget;
struct ShowcaseFrame;

// Fills the window with the viewport image and draws the showcase's captions over it, in place of the panels.
void drawShowcaseOverlay(const ShowcaseFrame& frame, const ViewportTarget& viewport, uint32_t visibleDraws,
                         size_t totalDraws);
