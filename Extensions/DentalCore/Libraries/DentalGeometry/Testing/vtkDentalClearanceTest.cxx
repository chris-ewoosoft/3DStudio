// Unit tests for vtkDentalClearance (T025).
#include "vtkDentalClearance.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

class vtkDentalClearanceTest
{
public:
  static int TestPointToSegment(int, char* [])
  {
    // Point above the middle of a segment along X.
    const double p[3] = { 0.0, 0.0, 1.0 };
    const double a[3] = { -1.0, 0.0, 0.0 };
    const double b[3] = { 1.0, 0.0, 0.0 };
    double d = vtkDentalClearance::PointToSegmentDistanceMM(p, a, b);
    if (std::fabs(d - 1.0) > 1e-9)
    {
      std::cerr << "Expected 1.0, got " << d << std::endl;
      return EXIT_FAILURE;
    }
    // Projection outside the segment clamps to the endpoint.
    const double q[3] = { 5.0, 0.0, 0.0 };
    d = vtkDentalClearance::PointToSegmentDistanceMM(q, a, b);
    if (std::fabs(d - 4.0) > 1e-9)
    {
      std::cerr << "Expected 4.0, got " << d << std::endl;
      return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
  }

  static int TestMinPointSetDistance(int, char* [])
  {
    std::vector<double> a = { 0.0, 0.0, 0.0, 10.0, 0.0, 0.0 };
    std::vector<double> b = { 3.0, 4.0, 0.0 };
    double d = vtkDentalClearance::MinPointSetDistanceMM(a, b);
    if (std::fabs(d - 5.0) > 1e-9)
    {
      std::cerr << "Expected 5.0, got " << d << std::endl;
      return EXIT_FAILURE;
    }
    // Malformed input stays at max().
    std::vector<double> bad = { 0.0, 0.0 };
    if (vtkDentalClearance::MinPointSetDistanceMM(bad, b) <= 0.0)
    {
      std::cerr << "Malformed input should yield max distance" << std::endl;
      return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
  }

  static int TestSegmentsIntersect(int, char* [])
  {
    // Crossing segments in the XY plane.
    const double a0[3] = { -1.0, 0.0, 0.0 }, a1[3] = { 1.0, 0.0, 0.0 };
    const double b0[3] = { 0.0, -1.0, 0.0 }, b1[3] = { 0.0, 1.0, 0.0 };
    if (!vtkDentalClearance::SegmentsIntersect(a0, a1, b0, b1, 1e-6))
    {
      std::cerr << "Crossing segments should intersect" << std::endl;
      return EXIT_FAILURE;
    }
    // Parallel offset segments must not intersect.
    const double c0[3] = { -1.0, 2.0, 0.0 }, c1[3] = { 1.0, 2.0, 0.0 };
    if (vtkDentalClearance::SegmentsIntersect(a0, a1, c0, c1, 1e-6))
    {
      std::cerr << "Offset segments should not intersect" << std::endl;
      return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
  }

  static int TestInsufficientDataNotSafe(int, char* [])
  {
    // Without triangle connectivity the result must be InsufficientData,
    // never Ok -- the class must not conclude safety on partial data.
    vtkDentalClearance* clearance = vtkDentalClearance::New();
    const double placement[16] = {
      1, 0, 0, 0,
      0, 1, 0, 0,
      0, 0, 1, 0,
      0, 0, 0, 1 };
    clearance->SetImplantSurface({ 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 1.0, 1.0, 0.0 }, placement);
    clearance->SetReferenceSurface({ 0.0, 0.0, 2.0, 1.0, 0.0, 2.0, 0.5, 1.0, 2.0 }, {});
    vtkDentalClearance::Result result = clearance->EvaluateClearance();
    if (result.Status != vtkDentalClearance::InsufficientData)
    {
      std::cerr << "Expected InsufficientData without connectivity" << std::endl;
      vtkDentalClearance::Delete(clearance);
      return EXIT_FAILURE;
    }
    if (std::fabs(result.MinClearanceMM - 2.0) > 1e-9)
    {
      std::cerr << "Expected 2.0 mm clearance, got " << result.MinClearanceMM << std::endl;
      vtkDentalClearance::Delete(clearance);
      return EXIT_FAILURE;
    }
    vtkDentalClearance::Delete(clearance);
    return EXIT_SUCCESS;
  }

  static int TestIntersectionDetected(int, char* [])
  {
    // Implant polygon (square outline) intersecting a reference triangle.
    vtkDentalClearance* clearance = vtkDentalClearance::New();
    const double placement[16] = {
      1, 0, 0, 0,
      0, 1, 0, 0,
      0, 0, 1, 0,
      0, 0, 0, 1 };
    const std::vector<double> implant = {
      -1.0, -1.0, 0.0,
       1.0, -1.0, 0.0,
       1.0,  1.0, 0.0,
      -1.0,  1.0, 0.0 };
    const std::vector<double> reference = {
      0.0, -3.0, 0.0,   // t0 below the square
      0.0,  3.0, 0.0,   // t1 above the square
      3.0,  0.0, 0.0 }; // t2 to the right; edge t0-t1 crosses the square
    const std::vector<int> triangles = { 0, 1, 2 };
    clearance->SetImplantSurface(implant, placement);
    clearance->SetReferenceSurface(reference, triangles);
    vtkDentalClearance::Result result = clearance->EvaluateClearance();
    if (result.Status != vtkDentalClearance::Ok || !result.Intersects)
    {
      std::cerr << "Expected Ok + Intersects for crossing geometry" << std::endl;
      vtkDentalClearance::Delete(clearance);
      return EXIT_FAILURE;
    }
    vtkDentalClearance::Delete(clearance);
    return EXIT_SUCCESS;
  }
};

int vtkDentalClearanceTest(int, char* [] )
{
  int failures = 0;
  failures += vtkDentalClearanceTest::TestPointToSegment(0, nullptr);
  failures += vtkDentalClearanceTest::TestMinPointSetDistance(0, nullptr);
  failures += vtkDentalClearanceTest::TestSegmentsIntersect(0, nullptr);
  failures += vtkDentalClearanceTest::TestInsufficientDataNotSafe(0, nullptr);
  failures += vtkDentalClearanceTest::TestIntersectionDetected(0, nullptr);
  return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}