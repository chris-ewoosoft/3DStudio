#include "vtkDentalCaseStore.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace fs = std::filesystem;

namespace
{
int Failures = 0;

void Check(bool condition, const char* what)
{
  if (!condition)
  {
    std::cerr << "FAIL: " << what << "\n";
    ++Failures;
  }
}
}

int vtkDentalCaseStoreTest(int, char*[])
{
  // Temporary directory for manifests.
  const fs::path dir = fs::temp_directory_path() / "vtkDentalCaseStoreTest";
  fs::remove_all(dir);

  vtkDentalCaseStore* store = vtkDentalCaseStore::New();
  store->SetCaseDirectory(dir.string().c_str());

  // --- Save + load round trip -------------------------------------------------
  {
    double tf[16] = {
      1, 0, 0, 0,
      0, 1, 0, 0,
      0, 0, 1, 0,
      10, 20, 30, 1
    };
    Check(store->SaveManifest("case_001", "C:/data/patient1", "mm", tf, "round trip"),
      "save manifest");
    Check(store->CaseExists("case_001"), "case exists after save");

    std::string src, units, notes;
    double tf2[16];
    int version = 0;
    Check(store->LoadManifest("case_001", src, units, tf2, notes, version), "load manifest");
    Check(src == "C:/data/patient1", "source path round trip");
    Check(units == "mm", "units round trip");
    Check(notes == "round trip", "notes round trip");
    Check(version == vtkDentalCaseStore::CurrentFormatVersion, "format version round trip");
    bool tfOk = true;
    for (int i = 0; i < 16; ++i)
    {
      if (std::fabs(tf2[i] - tf[i]) > 1e-12) { tfOk = false; }
    }
    Check(tfOk, "transform round trip");
  }

  // --- Invalid ids rejected ------------------------------------------------------
  {
    double tf[16] = { 0 };
    Check(!store->SaveManifest("bad id!", "x", "mm", tf, ""), "invalid id rejected");
    Check(!store->SaveManifest("", "x", "mm", tf, ""), "empty id rejected");
  }

  // --- Missing manifest ----------------------------------------------------------
  {
    std::string src, units, notes;
    double tf[16];
    int version = 0;
    Check(!store->LoadManifest("nonexistent", src, units, tf, notes, version),
      "missing manifest rejected");
  }

  // --- List cases ---------------------------------------------------------------
  {
    double tf[16] = { 0 };
    store->SaveManifest("case_002", "x", "mm", tf, "");
    store->SaveManifest("case_003", "x", "mm", tf, "");
    const std::vector<std::string> ids = store->ListCases();
    Check(ids.size() == 3, "list returns all cases");
    Check(ids[0] == "case_001" && ids[1] == "case_002" && ids[2] == "case_003",
      "list is sorted");
  }

  // --- Future format version rejected --------------------------------------------
  {
    const std::string path = (dir / "case_future.manifest.json").string();
    {
      std::ofstream out(path);
      out << "{\"formatVersion\": 99, \"caseId\": \"case_future\", "
             "\"dicomSourcePath\": \"x\", \"units\": \"mm\", "
             "\"transformRAS\": [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0], \"notes\": \"\"}";
    }
    std::string src, units, notes;
    double tf[16];
    int version = 0;
    Check(!store->LoadManifest("case_future", src, units, tf, notes, version),
      "future format version rejected");
  }

  fs::remove_all(dir);
  store->Delete();

  if (Failures == 0)
  {
    std::cout << "vtkDentalCaseStoreTest: ALL PASSED\n";
    return EXIT_SUCCESS;
  }
  std::cout << "vtkDentalCaseStoreTest: " << Failures << " FAILURE(S)\n";
  return EXIT_FAILURE;
}