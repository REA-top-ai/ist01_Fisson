#include <iostream>
#include <fstream>
#include <vector>
#include <iterator>

static bool load_file_bytes(const char* path, std::vector<unsigned char>& bytes) {
    std::ifstream file(path, std::ios::binary);
    if (!file) { return false; }
    bytes.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    return true;
}

static int read2(const unsigned char* b, int pos) {
    return b[pos] | (b[pos + 1] << 8);
}
static int read4(const unsigned char* b, int pos) {
    return b[pos] | (b[pos + 1] << 8) | (b[pos + 2] << 16) | (b[pos + 3] << 24);
}

static void print_pixel(const unsigned char* buffer, int x, int y,
                        int data_offset, int palette_offset, int width, int bitcount) {
    int row_size = (width * bitcount + 31) / 32 * 4;   // строка выровнена до 4 байт
    int row_start = data_offset + y * row_size;
    int pos;

    if (bitcount == 24 || bitcount == 32) {
        
        pos = row_start + x * (bitcount / 8);
    } else {
        int bit = x * bitcount;
        int byte = buffer[row_start + bit / 8];
        int index = (byte >> (8 - bitcount - bit % 8)) & ((1 << bitcount) - 1);
        pos = palette_offset + index * 4;
    }

    std::cout << "R: " << (int)buffer[pos + 2]
              << " G: " << (int)buffer[pos + 1]
              << " B: " << (int)buffer[pos] << '\n';
}

int main(const int argc, char** argv) {
    const char* path = argc > 1 ? argv[1] : "lena.bmp";

    std::vector<unsigned char> data;
    if (!load_file_bytes(path, data) || data.size() < 54) {
        std::cerr << "Cant load file" << std::endl;
        return 1;
    }
    const unsigned char* buffer = data.data();
    if (buffer[0] != 'B' || buffer[1] != 'M') {
        std::cerr << "Not a BMP file" << std::endl;
        return 1;
    }

    int file_size       = read4(buffer, 2);
    int data_offset     = read4(buffer, 10);
    int info_size       = read4(buffer, 14);
    int width           = read4(buffer, 18);
    int height          = read4(buffer, 22);
    int planes          = read2(buffer, 26);
    int bitcount        = read2(buffer, 28);
    int compression     = read4(buffer, 30);
    int imgsize         = read4(buffer, 34);
    int xpix            = read4(buffer, 38);
    int ypix            = read4(buffer, 42);
    int colorsused      = read4(buffer, 46);
    int colorsimportant = read4(buffer, 50);

    std::cout << "2b headers.bitmap_signature : " << buffer[0] << buffer[1] << '\n';
    std::cout << "4b headers.bitmap_file_size : " << file_size << '\n';
    std::cout << "4b headers.bitmap_data_offset : " << data_offset << '\n';
    std::cout << "4b headers.bitmap_info_header_size : " << info_size << '\n';
    std::cout << "4b headers.bitmap_width : " << width << '\n';
    std::cout << "4b headers.bitmap_height : " << height << '\n';
    std::cout << "2b headers.bitmap_planes : " << planes << '\n';
    std::cout << "2b headers.bitmap_bits_per_pixel : " << bitcount << '\n';
    std::cout << "4b headers.bitmap_compression : " << compression << '\n';
    std::cout << "4b headers.bitmap_image_size : " << imgsize << '\n';
    std::cout << "4b headers.bitmap_XpixelsPerM : " << xpix << '\n';
    std::cout << "4b headers.bitmap_YpixelsPerM : " << ypix << '\n';
    std::cout << "4b headers.bitmap_ColorsUsed : " << colorsused << '\n';
    std::cout << "4b headers.bitmap_ColorsImportant : " << colorsimportant << '\n';

    int palette_offset = 14 + info_size;   
    std::cout << "top left     : ";
    print_pixel(buffer, 0, height - 1, data_offset, palette_offset, width, bitcount);
    std::cout << "top right    : ";
    print_pixel(buffer, width - 1, height - 1, data_offset, palette_offset, width, bitcount);
    std::cout << "bottom left  : ";
    print_pixel(buffer, 0, 0, data_offset, palette_offset, width, bitcount);
    std::cout << "bottom right : ";
    print_pixel(buffer, width - 1, 0, data_offset, palette_offset, width, bitcount);

    return 0;
}