#version 440
// SPDX-License-Identifier: GPL-3.0-or-later
layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;
layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 pixels; // this screen
    vec2 origin; // of this screen in the whole picture, in pixels
    vec2 pitch;  // from one character to the next, in pixels
    vec2 cell;   // a character in the sheet, in whole pixels
    vec2 grid;   // the whole picture, in characters
    float ambient; // how much a character lights its background
    vec4 ground;
};
layout(binding = 1) uniform sampler2D cells;
layout(binding = 2) uniform sampler2D glyphs;

void main() {
    vec2 p = floor(qt_TexCoord0 * pixels) + origin;
    vec2 c = floor((p + .5) / pitch);
    vec2 in_cell = clamp(p - ceil(c * pitch - .5), vec2(0.), cell - 1.);
    vec4 it = texture(cells, (min(c, grid - 1.) + .5) / grid);
    float k = clamp(floor(it.a * 255. + .5) - 32., 0., 94.);
    vec2 slot = vec2(mod(k, 16.), floor(k / 16.));
    float ink = texture(glyphs, (slot * cell + in_cell + .5) / (cell * vec2(16., 6.))).r;
    fragColor = vec4(ground.rgb + it.rgb * (ambient + (1. - ambient) * ink), 1.) * qt_Opacity;
}
