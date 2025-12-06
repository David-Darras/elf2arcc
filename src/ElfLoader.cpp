//============================================================================================
/**
 * @file    ElfLoader.cpp
 * @brief   Implementation of the ElfLoader class for ELF 32-bit binary parsing.
 * @author  David Darras
 * @date    2025.12.03
 *
 * This file implements the logic for loading ELF files from disk, verifying
 * their integrity (magic numbers, headers), and mapping their segments (Text, Data, RoData)
 * into accessible memory buffers.
 */
//============================================================================================

#include "ElfLoader.h"
#include "ElfLocal.h"

#include <cstring>
#include <fstream>
#include <iostream>
#include <stdexcept>

//--------------------------------------------------------------------------------------------
/**
 * @brief   Constructor: Loads and parses the ELF file immediately.
 *
 * @param   filename    The path to the ELF file to load.
 */
//--------------------------------------------------------------------------------------------
ElfLoader::ElfLoader(const std::string &filename) {
  loadData(filename);
  parseHeaders();
}

//--------------------------------------------------------------------------------------------
/**
 * @brief   Reads the raw file content into the internal vector.
 *
 * Uses std::ifstream to read the file in binary mode.
 *
 * @param   filename    The file path.
 *
 * @throws  std::runtime_error If the file cannot be opened or is empty.
 */
//--------------------------------------------------------------------------------------------
void ElfLoader::loadData(const std::string &filename) {
  // Open file at the end (ate) to get the size immediately
  std::ifstream file(filename, std::ios::binary | std::ios::ate);

  if (!file) {
    throw std::runtime_error("Error opening file: " + filename);
  }

  const std::streamsize size = file.tellg();
  if (size <= 0) {
    throw std::runtime_error("File is empty!");
  }

  // Go back to the beginning
  file.seekg(0, std::ios::beg);

  // Resize the vector to fit the file
  m_fileData.resize(size);

  // Read the file data directly into the vector's buffer
  if (!file.read(reinterpret_cast<char *>(m_fileData.data()), size)) {
    throw std::runtime_error("Error reading file content!");
  }
}

//--------------------------------------------------------------------------------------------
/**
 * @brief   Validates headers and maps internal pointers to segments.
 *
 * Performs strict validation on the ELF structure:
 * - Checks Magic Number and File Type (Must be EXEC).
 * - Checks Segment alignment (Word aligned).
 * - Checks Segment contiguity in memory.
 * - Checks Segment ordering (Code -> ROData -> Data).
 *
 * @throws  std::runtime_error If the ELF format is invalid or constraints are not met.
 */
//--------------------------------------------------------------------------------------------
void ElfLoader::parseHeaders() {
  // 1. Basic Size Check
  if (m_fileData.size() < sizeof(Elf32_Ehdr)) {
    throw std::runtime_error("File is too small to be a valid ELF.");
  }

  // Cast raw data to ELF Header struct
  const auto *elfHdr = reinterpret_cast<const Elf32_Ehdr *>(m_fileData.data());

  // 2. Validate Magic Number
  if (std::memcmp(elfHdr->e_ident, ELF_MAGIC, 4) != 0) {
    throw std::runtime_error("Invalid ELF file: WRONG MAGIC NUMBER!");
  }

  // 3. Validate ELF Type (Must be Executable)
  // We use le_hword() to ensure correct endianness
  if (le_hword(elfHdr->e_type) != ET_EXEC) {
    throw std::runtime_error("Invalid ELF file: WRONG TYPE (Must be EXEC)!");
  }

  // 4. Get Program Headers Info
  const u16 phNum = le_hword(elfHdr->e_phnum);
  const u32 phOff = le_word(elfHdr->e_phoff);

  if (phNum > 3) {
    throw std::runtime_error("Too many segments! (Max 3 allowed)");
  }

  // Ensure Program Headers are within file bounds
  if (phOff + phNum * sizeof(Elf32_Phdr) > m_fileData.size()) {
    throw std::runtime_error("Program headers offset is outside the file bounds.");
  }

  const auto *pHdrBase = reinterpret_cast<const Elf32_Phdr *>(m_fileData.data() + phOff);

  u32 baseAddr = 0;
  u32 topAddr = 0;

  // 5. Iterate over Segments
  for (u16 i = 0; i < phNum; ++i) {
    const Elf32_Phdr &cur = pHdrBase[i];

    // Read and swap endianness if necessary
    const u32 fileOff = le_word(cur.p_offset);
    const u32 flags = le_word(cur.p_flags);
    const u32 memSize = le_word(cur.p_memsz);
    const u32 fileSize = le_word(cur.p_filesz);
    const u32 memPos = le_word(cur.p_vaddr);

    // Skip empty segments
    if (memSize == 0) continue;

    // Security: Ensure segment data is within file bounds
    if (fileOff + fileSize > m_fileData.size()) {
      throw std::runtime_error("Segment data points outside the file!");
    }

    // Logic check: Base Address
    if (i == 0) {
      baseAddr = memPos;
    } else if (memPos != topAddr) {
      // Logic check: Contiguity
      throw std::runtime_error("Non-contiguous segments detected!");
    }

    // Logic check: Word Alignment (4 bytes)
    if (memSize & 0b11) {
      throw std::runtime_error("The segment size is not word-aligned!");
    }
    if (fileSize & 0b11) {
      throw std::runtime_error("The loadable part of the segment is not word-aligned!");
    }

    // Logic check: BSS is only allowed in Data segment
    if (flags != SEG_DATA && memSize != fileSize) {
      throw std::runtime_error("Only the data segment can have a BSS!");
    }

    // Pointer to the actual data inside our vector
    const u8 *currentSegPtr = m_fileData.data() + fileOff;

    switch (flags) {
      case SEG_CODE: // 5
        if (m_codeSeg) throw std::runtime_error("Too many code segments");
        if (m_rodataSeg || m_dataSeg) throw std::runtime_error("Code segment must be the first");

        m_codeSeg = currentSegPtr;
        m_codeSegSize = memSize;
        break;

      case SEG_RODATA: // 4
        if (m_rodataSeg) throw std::runtime_error("Too many rodata segments");
        if (m_dataSeg) throw std::runtime_error("Data segment must be before the code segment (Logic Error)");

        m_rodataSeg = currentSegPtr;
        m_rodataSegSize = memSize;
        break;

      case SEG_DATA: // 6
        if (m_dataSeg) throw std::runtime_error("Too many data segments");

        m_dataSeg = currentSegPtr;
        m_dataSegSize = fileSize;
        m_bssSize = memSize - fileSize;
        break;

      default:
        throw std::runtime_error("Invalid segment flag found: " + std::to_string(flags));
    }

    // Calculate next expected address (aligning up if necessary, though checks above enforce alignment)
    topAddr = memPos + memSize + (memSize & 3 ? 4 - (memSize & 3) : 0);
  }

  // 6. Final Global Checks
  if (topAddr - baseAddr >= 0x200000) {
    std::cerr <<
        "[WARNING] The executable is bigger than 2 MiB! Only 3 MiB are left for heap memory, plugin may be unstable!"
        << std::endl;
  }

  if (le_word(elfHdr->e_entry) != baseAddr) {
    throw std::runtime_error("Entrypoint should be equal to the Base Address!");
  }
}
