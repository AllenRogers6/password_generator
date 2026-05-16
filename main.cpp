#include <cstring>
#include <iostream>
#include <sodium.h>
#include <string>
#include <vector>

const std::string LOWERCASE = "abcdefghijklmnopqrstuvwxyz";
const std::string UPPERCASE = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
const std::string DIGITS = "0123456789";
const std::string SYMBOLS = "!@#$%^&*()-_=+[]{}|;:,.<>?/";

using CharSets = std::vector<std::string>;

void show_usage(const char *prog) {
  std::cerr << "Usage: " << prog << " [options]\n"
            << "Options:\n"
            << "  -l LENGTH   Password length (default 20)\n"
            << "  -c CHARS    Character sets to use:\n"
            << "                a = lowercase\n"
            << "                A = uppercase\n"
            << "                1 = digits\n"
            << "                ! = symbols\n"
            << "                * = all of the above\n"
            << "              Default: *\n"
            << "  -x STRING   Exclude characters from the generated set\n"
            << "  -h          Show this help\n";
}

std::string build_pool(const std::string &sets, const std::string &exclude) {
  CharSets chosen;
  for (char c : sets) {
    switch (c) {
    case 'a':
      chosen.push_back(LOWERCASE);
      break;
    case 'A':
      chosen.push_back(UPPERCASE);
      break;
    case '1':
      chosen.push_back(DIGITS);
      break;
    case '!':
      chosen.push_back(SYMBOLS);
      break;
    case '*':
      return build_pool("aA1!", exclude);
    default:
      std::cerr << "Unknown character set: " << c << "\n";
      exit(1);
    }
  }

  std::string pool;
  for (const auto &s : chosen)
    pool += s;

  if (!exclude.empty()) {
    std::string filtered;
    for (char c : pool) {
      if (exclude.find(c) == std::string::npos)
        filtered += c;
    }
    return filtered;
  }
  return pool;
}

int main(int argc, char *argv[]) {
  if (sodium_init() < 0) {
    std::cerr << "libsodium initialisation failed\n";
    return 1;
  }

  size_t length = 20;
  std::string sets = "*";
  std::string exclude;

  for (int i = 1; i < argc; ++i) {
    if (std::strcmp(argv[i], "-l") == 0 && i + 1 < argc) {
      length = std::stoul(argv[++i]);
    } else if (std::strcmp(argv[i], "-c") == 0 && i + 1 < argc) {
      sets = argv[++i];
    } else if (std::strcmp(argv[i], "-x") == 0 && i + 1 < argc) {
      exclude = argv[++i];
    } else if (std::strcmp(argv[i], "-h") == 0) {
      show_usage(argv[0]);
      return 0;
    } else {
      std::cerr << "Unknown option: " << argv[i] << "\n";
      show_usage(argv[0]);
      return 1;
    }
  }

  std::string pool = build_pool(sets, exclude);
  if (pool.empty()) {
    std::cerr << "Error: resulting character pool is empty\n";
    return 1;
  }

  std::string password;
  password.reserve(length);
  for (size_t i = 0; i < length; ++i) {
    uint32_t idx = randombytes_uniform(pool.size());
    password.push_back(pool[idx]);
  }

  std::cout << password << std::endl;
  return 0;
}
