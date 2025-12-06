//============================================================================================
/**
 * @file    ElfLoader.h
 * @brief   Handles the loading and parsing of 32-bit ELF executables.
 * @author  David Darras
 * @date    2025.12.03
 *
 * It reads the file into a memory buffer and provides direct access pointers
 * to the specific segments (Code, Read-Only Data, Data).
 */
//============================================================================================

#ifndef ELF2ARCC_ELFLOADER_H
#define ELF2ARCC_ELFLOADER_H

#include <string>
#include <vector>
#include "types.h"

//--------------------------------------------------------------------------------------------
/**
 * @class   ElfLoader
 * @brief   Handles the loading and parsing of 32-bit ELF executables.
 */
//--------------------------------------------------------------------------------------------
class ElfLoader {
public:
  //--------------------------------------------------------------------------------------------
  /**
   * @brief   Constructor: Loads and parses the ELF file immediately.
   *
   * Opens the file, reads its content into memory, and validates the ELF headers.
   *
   * @param   filename    The path to the ELF file to load.
   *
   * @throws  std::runtime_error If the file cannot be opened, read, or if the ELF format is invalid.
   */
  //--------------------------------------------------------------------------------------------
  explicit ElfLoader(const std::string &filename);

  //--------------------------------------------------------------------------------------------
  /**
   * @brief   Destructor.
   *
   * Automatically releases the memory buffer containing the file data.
   */
  //--------------------------------------------------------------------------------------------
  ~ElfLoader() = default;

  //--------------------------------------------------------------------------------------------
  /**
   * @brief   Deleted copy constructor.
   *
   * Copying is disabled to prevent expensive duplication of the internal file buffer.
   */
  //--------------------------------------------------------------------------------------------
  ElfLoader(const ElfLoader &) = delete;

  //--------------------------------------------------------------------------------------------
  /**
   * @brief   Deleted assignment operator.
   */
  //--------------------------------------------------------------------------------------------
  ElfLoader &operator=(const ElfLoader &) = delete;

  //--------------------------------------------------------------------------------------------
  /**
   * @brief   Gets the pointer to the Code (.text) segment.
   *
   * @return  A pointer to the start of the code segment, or nullptr if not present.
   */
  //--------------------------------------------------------------------------------------------
  const u8 *getCode() const { return m_codeSeg; }

  //--------------------------------------------------------------------------------------------
  /**
   * @brief   Gets the size of the Code segment.
   *
   * @return  Size in bytes.
   */
  //--------------------------------------------------------------------------------------------
  u32 getCodeSize() const { return m_codeSegSize; }

  //--------------------------------------------------------------------------------------------
  /**
   * @brief   Gets the pointer to the Read-Only Data (.rodata) segment.
   *
   * @return  A pointer to the start of the rodata segment, or nullptr if not present.
   */
  //--------------------------------------------------------------------------------------------
  const u8 *getRoData() const { return m_rodataSeg; }

  //--------------------------------------------------------------------------------------------
  /**
   * @brief   Gets the size of the Read-Only Data segment.
   *
   * @return  Size in bytes.
   */
  //--------------------------------------------------------------------------------------------
  u32 getRoDataSize() const { return m_rodataSegSize; }

  //--------------------------------------------------------------------------------------------
  /**
   * @brief   Gets the pointer to the Data (.data) segment.
   *
   * @return  A pointer to the start of the data segment, or nullptr if not present.
   */
  //--------------------------------------------------------------------------------------------
  const u8 *getData() const { return m_dataSeg; }

  //--------------------------------------------------------------------------------------------
  /**
   * @brief   Gets the initialized size of the Data segment.
   *
   * @return  Size in bytes (excluding BSS).
   */
  //--------------------------------------------------------------------------------------------
  u32 getDataSize() const { return m_dataSegSize; }

  //--------------------------------------------------------------------------------------------
  /**
   * @brief   Gets the size of the BSS (Block Started by Symbol).
   *
   * This represents the memory size that should be zero-initialized
   * right after the Data segment.
   *
   * @return  Size in bytes.
   */
  //--------------------------------------------------------------------------------------------
  u32 getBssSize() const { return m_bssSize; }

private:
  //--------------------------------------------------------------------------------------------
  /**
   * @brief   Reads the raw file content into the internal vector.
   *
   * @param   filename    The file path.
   *
   * @throws  std::runtime_error If file I/O fails.
   */
  //--------------------------------------------------------------------------------------------
  void loadData(const std::string &filename);

  //--------------------------------------------------------------------------------------------
  /**
   * @brief   Validates headers and maps internal pointers to segments.
   *
   * @throws  std::runtime_error If magic numbers, types, or segment logic are invalid.
   */
  //--------------------------------------------------------------------------------------------
  void parseHeaders();

  /// Raw buffer containing the entire ELF file content.
  std::vector<u8> m_fileData;

  // Pointers into m_fileData (no ownership).
  const u8 *m_codeSeg = nullptr;
  const u8 *m_rodataSeg = nullptr;
  const u8 *m_dataSeg = nullptr;

  u32 m_codeSegSize = 0;
  u32 m_rodataSegSize = 0;
  u32 m_dataSegSize = 0;
  u32 m_bssSize = 0;
};

#endif // ELF2ARCC_ELFLOADER_H
