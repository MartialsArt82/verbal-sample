// MIT. Drawing primitives and bitmap glyphs derived from Sample Plugin SDK Screen Example.
#pragma once
struct Canvas {
    uint32_t* px;
    int w, h, stride;
    void fill(int x, int y, int fw, int fh, uint32_t c) {
        for (int j = std::max(0, y); j < std::min(h, y + fh); ++j)
            for (int i = std::max(0, x); i < std::min(w, x + fw); ++i) px[j * stride + i] = c;
    }
    void dot(int x, int y, uint32_t c) { if (x >= 0 && y >= 0 && x < w && y < h) px[y * stride + x] = c; }
    void disc(float cx, float cy, float r, uint32_t c) {
        for (int y = int(cy - r); y <= int(cy + r); ++y)
            for (int x = int(cx - r); x <= int(cx + r); ++x)
                if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r) dot(x, y, c);
    }
    // An arc of thickness `t` from angle a0 to a1 (radians, 0 up, clockwise).
    void arc(float cx, float cy, float r, float t, float a0, float a1, uint32_t c) {
        for (int y = int(cy - r - t); y <= int(cy + r + t); ++y)
            for (int x = int(cx - r - t); x <= int(cx + r + t); ++x) {
                float dx = x - cx, dy = y - cy, d = std::sqrt(dx * dx + dy * dy);
                if (std::fabs(d - r) > t / 2) continue;
                float a = std::atan2(dx, -dy);
                if (a >= a0 && a <= a1) dot(x, y, c);
            }
    }
    void line(float x0, float y0, float x1, float y1, uint32_t c) {
        int steps = int(std::max(std::fabs(x1 - x0), std::fabs(y1 - y0))) + 1;
        for (int s = 0; s <= steps; ++s) {
            float t = float(s) / float(steps);
            int x = int(std::lround(x0 + (x1 - x0) * t)), y = int(std::lround(y0 + (y1 - y0) * t));
            dot(x, y, c); dot(x, y + 1, c);
        }
    }
    // A 5 x 7 capital letter, digit or sign at twice its size: 14 pixels tall, 12 a character.
    void print(int x, int y, const char* s, uint32_t c, int scale = 2) {
        static const char* const chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789%.-#+/";
        static const uint8_t glyphs[][7] {
            {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},
            {31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{7,2,2,2,2,18,12},
            {17,18,20,24,20,18,17},{16,16,16,16,16,16,31},{17,27,21,21,17,17,17},{17,17,25,21,19,17,17},{14,17,17,17,17,17,14},
            {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
            {17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},{17,17,17,10,4,4,4},
            {31,1,2,4,8,16,31},{14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{31,2,4,2,1,17,14},
            {2,6,10,18,31,2,2},{31,16,30,1,1,17,14},{6,8,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
            {14,17,17,15,1,2,12},{24,25,2,4,8,19,3},{0,0,0,0,0,12,12},{0,0,0,31,0,0,0},{10,31,10,10,31,10,0},{0,4,4,31,4,4,0},{1,2,2,4,8,8,16},
        };
        for (; *s; ++s, x += 6*scale) {
            const char* at = std::strchr(chars, *s);
            if (!at || !*s) continue;
            const uint8_t* g = glyphs[at - chars];
            for (int row = 0; row < 7; ++row)
                for (int col = 0; col < 5; ++col)
                    if (g[row] >> (4 - col) & 1) fill(x + col * scale, y + row * scale, scale, scale, c);
        }
    }
};
