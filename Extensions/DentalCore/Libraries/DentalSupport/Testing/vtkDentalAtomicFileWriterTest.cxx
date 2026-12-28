// Unit tests for vtkDentalAtomicFileWriter.
#include "vtkDentalAtomicFileWriter.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace
{
int failures = 0;

void Check(bool condition, const char* what)
{
  if (!condition)
  {
    std::cerr << "FAIL: " << what << "\n";
    ++failures;
  }
}

std::string ReadWholeFile(const std::string& path)
{
  std::ifstream in(path, std::ios::binary);
  std::ostringstream buffer;
  buffer << in.rdbuf();
  return buffer.str();
}
}

int vtkDentalAtomicFileWriterTest(int, char*[])
{
  const std::string path = "vtkDentalAtomicFileWriterTest.dat";
  const std::string tmp = path + ".tmp";
  std::remove(path.c_str());
  std::remove(tmp.c_str());

  vtkDentalAtomicFileWriter* writer = vtkDentalAtomicFileWriter::New();

  // Text round trip via UTF-8 bytes.
  const std::string text = "hello\nworld\n";
  Check(writer->WriteAtomicText(path, text), "WriteAtomicText succeeded");
  Check(ReadWholeFile(path) == text, "text content round trip");
  Check(std::remove(tmp.c_str()) != 0, "no .tmp leftover after success");
  Check(writer->GetLastErrorMessage().empty(), "no error after success");

  // Binary round trip with embedded NUL bytes.
  const std::vector<char> binary = { 'A', '\0', 'B', '\1', 'C', '\0', '\0' };
  Check(writer->WriteAtomic(path, binary), "WriteAtomic succeeded");
  {
    std::ifstream in(path, std::ios::binary);
    std::vector<char> back((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    Check(back == binary, "binary content round trip");
  }
  Check(std::remove(tmp.c_str()) != 0, "no .tmp leftover after binary write");

  // Failure: empty path.
  Check(!writer->WriteAtomicText("", "data"), "empty path rejected");
  Check(!writer->GetLastErrorMessage().empty(), "error message set for empty path");

  // Failure: path under a directory (cannot be created as a file).
  Check(!writer->WriteAtomicText(".", "data"), "directory path rejected");
  Check(!writer->GetLastErrorMessage().empty(), "error message set for directory path");

  // Failure: path whose parent directory does not exist.
  Check(!writer->WriteAtomicText("vtkDentalAtomicFileWriterTest_missing_dir\\x.dat", "data"),
    "nonexistent parent directory rejected");
  Check(!writer->GetLastErrorMessage().empty(), "error message set for missing parent directory");

  writer->Delete();

  std::remove(path.c_str());
  std::remove(tmp.c_str());

  if (failures == 0)
  {
    std::cout << "All vtkDentalAtomicFileWriterTest checks passed.\n";
    return EXIT_SUCCESS;
  }
  std::cerr << failures << " check(s) failed.\n";
  return EXIT_FAILURE;
}