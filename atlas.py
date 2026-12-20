# SPDX-License-Identifier: BSD-2-Clause
"""Pre-render printable ASCII at build time. No runtime font dependencies."""
import sys
from PIL import Image, ImageDraw, ImageFont

for name, size in [('title', 22), ('detail', 15)]:
    font = ImageFont.truetype(sys.argv[1], size)
    print('static const struct glyph', name, '[95] = {')
    for code in range(32, 127):
        ch = chr(code)
        im = Image.new('L', (26, 30))
        ImageDraw.Draw(im).text((1, 23), ch, anchor='ls', font=font, fill=255)
        print('{%d, {%s}},' % (round(font.getlength(ch)), ','.join(map(str, im.tobytes()))))
    print('};')
