#include <iostream>
#include <fstream>
#include <vector>
#include <iterator>
#include <algorithm>
#include <cmath>

struct Pixel {
    int R, G, B;
    double Y;  
};

static double luminance(int r, int g, int b) {
    return 0.2126 * r + 0.7152 * g + 0.0722 * b;
}

static int read2(const unsigned char* b, int pos) {
    return b[pos] | (b[pos + 1] << 8);
}
static int read4(const unsigned char* b, int pos) {
    return b[pos] | (b[pos + 1] << 8) | (b[pos + 2] << 16) | (b[pos + 3] << 24);
}

class Bitmap {
public:
    int width = 0;
    int height = 0;
    std::vector<Pixel> pixels;   

    bool Load(const char* path) {
        std::ifstream file(path, std::ios::binary);
        if (!file) { return false; }
        std::vector<unsigned char> data(std::istreambuf_iterator<char>(file), {});
        if (data.size() < 54 || data[0] != 'B' || data[1] != 'M') { return false; }

        const unsigned char* buffer = data.data();
        int data_offset = read4(buffer, 10);
        int info_size   = read4(buffer, 14);
        width           = read4(buffer, 18);
        height          = read4(buffer, 22);
        int bitcount    = read2(buffer, 28);

        int row_size = (width * bitcount + 31) / 32 * 4;   
        int palette_offset = 14 + info_size;              

        pixels.resize(width * height);
        for (int y = 0; y < height; y++) { 
            int row_start = data_offset + (height - 1 - y) * row_size;
            for (int x = 0; x < width; x++) {
                int pos;
                if (bitcount == 24 || bitcount == 32) {
                    pos = row_start + x * (bitcount / 8);
                } else {
                    int bit = x * bitcount;
                    int byte = buffer[row_start + bit / 8];
                    int index = (byte >> (8 - bitcount - bit % 8)) & ((1 << bitcount) - 1);
                    pos = palette_offset + index * 4;
                }
                Pixel p;
                p.B = buffer[pos];
                p.G = buffer[pos + 1];
                p.R = buffer[pos + 2];
                p.Y = luminance(p.R, p.G, p.B);
                pixels[y * width + x] = p;
            }
        }
        return true;
    }

    Pixel GetPixel(int x, int y) const {
        return pixels[y * width + x];
    }
    
    std::vector<int> Histogram(char channel) const {
        std::vector<int> hist(256, 0);
        for (const Pixel& p : pixels) {
            int value;
            if (channel == 'R')      value = p.R;
            else if (channel == 'G') value = p.G;
            else if (channel == 'B') value = p.B;
            else                     value = (int)std::round(p.Y);
            hist[value]++;
        }
        return hist;
    }

    static double Mean(const std::vector<int>& hist) {
        double sum = 0;
        int count = 0;
        for (int i = 0; i < 256; i++) {
            sum += (double)i * hist[i];
            count += hist[i];
        }
        return sum / count;
    }

    static int Median(const std::vector<int>& hist) {
        int total = 0;
        for (int i = 0; i < 256; i++) { total += hist[i]; }
        int count = 0;
        for (int i = 0; i < 256; i++) {
            count += hist[i];
            if (count * 2 >= total) { return i; }
        }
        return 255;
    }

    void Exposure() const {
        std::vector<int> hist = Histogram('Y');
        std::cout << "Exposure:  Y mean = " << Mean(hist)
                  << ", Y median = " << Median(hist) << '\n';
    }

    void WhiteBalance() {
        // 1. Суммы каналов
        double r_sum = 0, g_sum = 0, b_sum = 0;
        for (const Pixel& p : pixels) {
            r_sum += p.R;
            g_sum += p.G;
            b_sum += p.B;
        }
        double n = pixels.size();
        double r_avg = r_sum / n, g_avg = g_sum / n, b_avg = b_sum / n;

        double target = std::max({r_avg, g_avg, b_avg});
        double kr = target / r_avg, kg = target / g_avg, kb = target / b_avg;
        std::cout << "White balance gains: Kr = " << kr << ", Kg = " << kg << ", Kb = " << kb << '\n';

        for (Pixel& p : pixels) {
            p.R = std::min(255, (int)std::round(p.R * kr));
            p.G = std::min(255, (int)std::round(p.G * kg));
            p.B = std::min(255, (int)std::round(p.B * kb));
            p.Y = luminance(p.R, p.G, p.B);
        }

        for (char channel : {'R', 'G', 'B'}) {
            std::vector<int> hist = Histogram(channel);
            std::cout << channel << ": mean = " << Mean(hist)
                      << ", median = " << Median(hist) << '\n';
        }
    }
};

int main(const int argc, char** argv) {
    const char* path = argc > 1 ? argv[1] : "lena.bmp";

    Bitmap bmp;
    if (!bmp.Load(path)) {
        std::cerr << "Cant load file" << std::endl;
        return 1;
    }

    std::cout << "Size: " << bmp.width << " x " << bmp.height << '\n';
    Pixel p = bmp.GetPixel(0, 0);
    std::cout << "Pixel (0, 0): R: " << p.R << " G: " << p.G << " B: " << p.B << " Y: " << p.Y << '\n';

    bmp.Exposure();
    bmp.WhiteBalance();
    return 0;
}