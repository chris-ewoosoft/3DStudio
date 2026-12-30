/**
 * @class   vtkMRMLDentalViewerDisplayNode
 * @brief   Display node controlling the dental overlay appearance in the
 *          TimStudio Dental Viewer module.
 *
 * Stores overlay visibility and opacity so display settings are persisted
 * with the MRML scene (save/load) and can be observed by the Qt widget layer.
 */

#ifndef vtkMRMLDentalViewerDisplayNode_h
#define vtkMRMLDentalViewerDisplayNode_h

#include <vtkMRMLDisplayNode.h>

#include "vtkSlicerDentalViewerModuleMRMLExport.h"

class VTK_SLICER_DENTALVIEWER_MODULE_MRML_EXPORT vtkMRMLDentalViewerDisplayNode : public vtkMRMLDisplayNode
{
public:
  static vtkMRMLDentalViewerDisplayNode* New();
  vtkTypeMacro(vtkMRMLDentalViewerDisplayNode, vtkMRMLDisplayNode);
  void PrintSelf(ostream& os, vtkIndent indent) override;

  vtkMRMLNode* CreateNodeInstance() override;
  const char* GetNodeTagName() override { return "DentalViewerDisplay"; }

  //! Show/hide the dental arch overlay (default: true).
  vtkSetMacro(ShowArchOverlay, bool);
  vtkGetMacro(ShowArchOverlay, bool);
  vtkBooleanMacro(ShowArchOverlay, bool);

  //! Overlay opacity in [0, 1]; values are clamped (default: 0.8).
  virtual void SetOverlayOpacity(double opacity);
  vtkGetMacro(OverlayOpacity, double);

protected:
  vtkMRMLDentalViewerDisplayNode();
  ~vtkMRMLDentalViewerDisplayNode() override;
  vtkMRMLDentalViewerDisplayNode(const vtkMRMLDentalViewerDisplayNode&) = delete;
  void operator=(const vtkMRMLDentalViewerDisplayNode&) = delete;

  //! Read node attributes from XML file.
  void ReadXMLAttributes(const char** atts) override;
  //! Write this MRML node as XML into stream.
  void WriteXML(ostream& of, int indent) override;
  //! Copy the content of the specified node into this node.
  void Copy(vtkMRMLNode* node) override;

  bool ShowArchOverlay{true};
  double OverlayOpacity{0.8};
};

#endif