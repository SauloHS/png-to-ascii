#define STB_IMAGE_IMPLEMENTATION
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cstdint>
#include "stb_image.h"

// ASCII characters from darkest to lightest
const std::string ASCII_CHARS = "@%#*+=-:. ";

std::vector<std::vector<uint8_t>> load_png_image(const char* filename, int& width, int& height)
{
    int channels;
    unsigned char* image_data = stbi_load(filename, &width, &height, &channels, 0);
    if (!image_data) {
        std::cerr << "Error loading image: " << stbi_failure_reason() << std::endl;
        throw std::runtime_error("Failed to load image");
    }

    // Convert to grayscale
    std::vector<std::vector<uint8_t>> gray_image(height, std::vector<uint8_t>(width));

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int index = (y * width + x) * channels;
            uint8_t r = image_data[index];
            uint8_t g = image_data[index + 1];
            uint8_t b = image_data[index + 2];

            // Convert RGB to grayscale using luminance formula
            uint8_t gray = static_cast<uint8_t>(0.299 * r + 0.587 * g + 0.114 * b);
            gray_image[y][x] = gray;
        }
    }

    stbi_image_free(image_data);
    return gray_image;
}

std::string generate_ascii_art(const std::vector<std::vector<uint8_t>>& image, int width, int height, int target_width = 80)
{
    // Calculate new height to maintain aspect ratio
    // Adjust for ASCII character aspect ratio (typically taller than wide)
    double aspect_ratio = static_cast<double>(height) / width;
    int target_height = static_cast<int>(target_width * aspect_ratio * 0.5); // 0.5 compensation

    // Resize image (simple nearest neighbor)
    std::vector<std::vector<uint8_t>> resized_image(target_height, std::vector<uint8_t>(target_width));

    for (int y = 0; y < target_height; y++) {
        int src_y = static_cast<int>(static_cast<double>(y) * height / target_height);
        for (int x = 0; x < target_width; x++) {
            int src_x = static_cast<int>(static_cast<double>(x) * width / target_width);
            resized_image[y][x] = image[src_y][src_x];
        }
    }

    // Convert to ASCII
    std::string ascii_art;
    for (int y = 0; y < target_height; y++) {
        for (int x = 0; x < target_width; x++) {
            // Map 0-255 to 0-ASCII_CHARS.length()-1
            int index = (resized_image[y][x] * (ASCII_CHARS.length() - 1)) / 255;
            ascii_art += ASCII_CHARS[index];
        }
        ascii_art += '\n';
    }

    return ascii_art;
}

std::string generate_cpp_code(const std::string& ascii_art)
{
    std::string cpp_code = "#include <iostream>\n\nint main() {\n";

    size_t pos = 0;
    size_t next_pos;
    while ((next_pos = ascii_art.find('\n', pos)) != std::string::npos) {
        std::string line = ascii_art.substr(pos, next_pos - pos);
        // Escape quotes and backslashes in the line
        std::string escaped_line;
        for (char c : line) {
            if (c == '"' || c == '\\') {
                escaped_line += '\\';
            }
            escaped_line += c;
        }
        cpp_code += "    std::cout << \"" + escaped_line + "\" << std::endl;\n";
        pos = next_pos + 1;
    }

    // Handle last line if no trailing newline
    if (pos < ascii_art.length()) {
        std::string line = ascii_art.substr(pos);
        std::string escaped_line;
        for (char c : line) {
            if (c == '"' || c == '\\') {
                escaped_line += '\\';
            }
            escaped_line += c;
        }
        cpp_code += "    std::cout << \"" + escaped_line + "\" << std::endl;\n";
    }

    cpp_code += "    return 0;\n}\n";

    return cpp_code;
}

int main(int argc, char* argv[])
{
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <input.png>\n";
        return 1;
    }

    int width, height;
    try {
        std::vector<std::vector<uint8_t>> image = load_png_image(argv[1], width, height);
        std::string ascii_art = generate_ascii_art(image, width, height);
        std::string cpp_code = generate_cpp_code(ascii_art);

        std::cout << cpp_code;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}