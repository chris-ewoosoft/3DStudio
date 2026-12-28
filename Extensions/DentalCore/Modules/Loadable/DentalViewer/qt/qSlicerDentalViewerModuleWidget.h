/**
 * @class   qSlicerDentalViewerModuleWidget
 * @brief   Module widget for the TimStudio Dental Viewer module.
 *
 * Minimal UI-less widget: exposes arch-overlay visibility and opacity
 * controls bound to the vtkMRMLDentalViewerDisplayNode of the selected
 * vtkMRMLDentalViewerNode in the MRML scene.
 */

#ifndef qSlicerDentalViewerModuleWidget_h
#define qSlicerDentalViewerModuleWidget_h

#include <QtWidgets>
#include <vtkMRMLNode.h>

#include <qSlicerAbstractModuleWidget.h>

#include "vtkSlicerDentalViewerModuleQTExport.h"

class qSlicerDentalViewerModuleWidgetPrivate;
class vtkMRMLDentalViewerDisplayNode;
class vtkMRMLDentalViewerNode;

class VTK_SLICER_DENTALVIEWER_MODULE_QT_EXPORT qSlicerDentalViewerModuleWidget :
  public qSlicerAbstractModuleWidget
{
  Q_OBJECT

public:
  explicit qSlicerDentalViewerModuleWidget(QWidget* parent = nullptr);
  ~qSlicerDentalViewerModuleWidget() override;

  void setMRMLScene(vtkMRMLScene* scene) override;
  void setup() override;
  void enter() override;
  void exit() override;

protected:
  QScopedPointer<qSlicerDentalViewerModuleWidgetPrivate> d_ptr;

private:
  Q_DECLARE_PRIVATE(qSlicerDentalViewerModuleWidget);
  Q_DISABLE_COPY(qSlicerDentalViewerModuleWidget);

  void updateWidgetStateFromDisplayNode(vtkMRMLDentalViewerDisplayNode* displayNode);
};

#endif