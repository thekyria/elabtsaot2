// Fuzzes the import of power system files (io::importPowersystem): the schema
// check, the XML handler and Powersystem::validate(). See CONTRIBUTING.md.

#include "importerexporter.h"
#include "powersystem.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>

#include <sys/mman.h>
#include <sys/types.h>
#include <unistd.h>

// The importer takes a file name, so the input goes into a file in memory
extern "C" int LLVMFuzzerTestOneInput(uint8_t const* data, size_t size) {
  static int const fd = memfd_create("powersystem.xml", 0);
  static std::string const path = "/proc/self/fd/" + std::to_string(fd);
  // The importer reports every rejected file on cout
  std::cout.setstate(std::ios::badbit);

  if (fd == -1 || ftruncate(fd, 0) != 0 ||
      pwrite(fd, data, size, 0) != static_cast<ssize_t>(size))
    std::abort();

  elabtsaot::Powersystem pws("fuzz", 100, 50);
  elabtsaot::io::importPowersystem(path, &pws);
  return 0;
}
