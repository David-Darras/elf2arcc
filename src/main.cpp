//============================================================================================
/**
 * @file    main.cpp
 * @brief   Main entry point for the Elf2Arcc tool.
 * @author  David Darras
 * @date    2025.12.03 (Corrected: 2025.12.03)
 *
 * This program loads an ELF file, extracts its loadable segments, and generates
 * an Action Replay "E-Type" (Patch Code) string to inject the binary payload
 * into the 3DS memory at a specific address (tgtAddress) and injects a branch
 * instruction at a source address (srcAddress).
 */
//============================================================================================

#include <iostream>
#include <vector>
#include <string>
#include <cstdio>  // for printf
#include <cstring> // for std::memcpy

#include "ElfLoader.h"

//--------------------------------------------------------------------------------------------
/**
 * @brief   Application Entry Point.
 *
 * Usage: ./elf2arcc <filename.elf> <src_address_hook_hex> <target_address_payload_hex>
 * Example: ./elf2arcc sango_plugin.elf 0x00122938 0x00696000
 *
 * @param   argc    Argument count.
 * @param   argv    Argument values.
 *
 * @return  0 on success, 1 on error.
 */
//--------------------------------------------------------------------------------------------
int main(int argc, char *argv[]) {
  // 1. Argument Validation
  if (argc < 4) {
    std::cerr << "Usage: " << argv[0] << " <filename.elf> <src_address_hook_hex> <target_address_payload_hex>" << std::endl;
    std::cerr << "Example: " << argv[0] << " sango_plugin.elf 0x00122938 0x00696000" << std::endl;
    return 1;
  }

  const std::string filename = argv[1];
  const std::string srcAddressStr = argv[2]; // Address in the game to inject the hook (e.g., 0x00122938)
  const std::string tgtAddressStr = argv[3]; // Target RAM address for the payload (e.g., 0x00696000)

  try {
    // 2. Parse the Target Addresses
    u32 srcAddress = std::strtoul(srcAddressStr.c_str(), nullptr, 16);
    u32 tgtAddress = std::strtoul(tgtAddressStr.c_str(), nullptr, 16);

    ElfLoader loader(filename);

    // 3. Flatten the Binary (Code + RoData + Data)
    u32 codeSize = loader.getCodeSize();
    u32 roSize = loader.getRoDataSize();
    u32 dataSize = loader.getDataSize();
    u32 totalSize = codeSize + roSize + dataSize;

    // The total size of the payload for a 'E' code must be a multiple of 8 bytes (two 32-bit words).
    // We add padding (0x00) if needed.
    u32 paddedSize = (totalSize + 7) & ~7;

    if (totalSize == 0) {
      std::cerr << "Error: The ELF file has no loadable data!" << std::endl;
      return 1;
    }

    // Allocate buffer with padding
    std::vector<u8> payload(paddedSize, 0x00);
    u8 *cursor = payload.data();

    // Copy segments sequentially
    if (loader.getCode() && codeSize > 0) {
      std::memcpy(cursor, loader.getCode(), codeSize);
      cursor += codeSize;
    }

    if (loader.getRoData() && roSize > 0) {
      std::memcpy(cursor, loader.getRoData(), roSize);
      cursor += roSize;
    }

    if (loader.getData() && dataSize > 0) {
      std::memcpy(cursor, loader.getData(), dataSize);
      cursor += dataSize;
    }

    // A. Generate the ARM Branch/Jump Instruction (B or BL)
    s32 branchOffset = (s32)tgtAddress - (s32)(srcAddress + 8);

    // Check if the branch is within the 26-bit range (-32MB to +32MB)
    if (branchOffset > 0x3FFFFFF || branchOffset < -0x4000000) {
        std::cerr << "Warning: Branch offset is too large. Branch instruction might fail." << std::endl;
    }

    // Right shift by 2 to get the word offset, then mask to 24 bits
    u32 instruction_word = 0xEA000000 | ((branchOffset / 4) & 0xFFFFFF); // Using B (Branch)

    printf("0%07X %08X\n", srcAddress, instruction_word);

    printf("E%07X %08X\n", tgtAddress, paddedSize);

    for (u32 i = 0; i < paddedSize; i += 4) {
        u32 word;
        std::memcpy(&word, &payload[i], 4);
        u32 swappedWord = word;
        u32 ar_word = (payload[i+3] << 24) | (payload[i+2] << 16) | (payload[i+1] << 8) | payload[i];

        printf("%08X", ar_word);
        if (i + 4 < paddedSize) {
          if ((i + 4) % 8 == 0) {
            printf("\n");
          } else {
            printf(" ");
          }
        }
    }

    printf("\n");

  } catch (const std::exception &e) {
    std::cerr << "[FATAL ERROR] " << e.what() << std::endl;
    return 1;
  }

  return 0;
}