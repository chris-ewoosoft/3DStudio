/**
 * @class   vtkMRMLDentalViewerNode
 * @brief   MRML scene node storing per-viewer display state for the
 *          TimStudio Dental Viewer module.
 *
 * The node holds viewer settings (arch centerline / nerve path visibility,
 * window/level, active volume name) as MRML node members so that the scene
 * save/load (MRML scene serialization) persists viewer settings together
 * with the rest of the scene.
 */

#ifndef vtkMRMLDentalViewerNode_h
#define vtkMRMLDentalViewerNode_h

#include <vtkMRMLNode.h>

#include "vtkSlicerDentalViewerModuleMRMLExport.h"

class VTK_SLICER_DENTALVIEWER_MODULE_MRML_EXPORT vtkMRMLDentalViewerNode : public vtkMRMLNode
{
public:
  static vtkMRMLDentalViewerNode* New();
  vtkTypeMacro(vtkMRMLDentalViewerNode, vtkMRMLNode);
  void PrintSelf(ostream& os, vtkIndent indent) override;

  vtkMRMLNode* CreateNodeInstance() override;
  const char* GetNodeTagName() override { return "DentalViewer"; }

  /// Show the arch centerline overlay in the viewer.
  vtkSetMacro(ShowArchCenterline, bool);
  vtkGetMacro(ShowArchCenterline, bool);
  vtkBooleanMacro(ShowArchCenterline, bool);

  /// Show the nerve canal path overlay in the viewer.
  vtkSetMacro(ShowNervePath, bool);
  vtkGetMacro(ShowNervePath, bool);
  vtkBooleanMacro(ShowNervePath, bool);

  /// Window width applied to the displayed volume.
  vtkSetMacro(WindowWidth, double);
  vtkGetMacro(WindowWidth, double);

  /// Window level applied to the displayed volume.
  vtkSetMacro(WindowLevel, double);
  vtkGetMacro(WindowLevel, double);

  /// Name of the volume currently displayed by this viewer.
  vtkSetStringMacro(ActiveVolumeName);
  vtkGetStringMacro(ActiveVolumeName);

protected:
  vtkMRMLDentalViewerNode();
  ~vtkMRMLDentalViewerNode() override;
  vtkMRMLDentalViewerNode(const vtkMRMLDentalViewerNode&) = delete;
  void operator=(const vtkMRMLDentalViewerNode&) = delete;

  //! Read node attributes from XML file.
  void ReadXMLAttributes(const char** atts) override;
  //! Write this MRML node as XML into stream.
  void WriteXML(ostream& of, int indent) override;
  //! Copy the content of the specified node into this node.
  void Copy(vtkMRMLNode* node) override;

  bool ShowArchCenterline{false};
  bool ShowNervePath{false};
  double WindowWidth{1500.0}; // dental bone preset default
  double WindowLevel{300.0};
  char* ActiveVolumeName{nullptr};

private:
  void InitDefaultValues();
};

#endif