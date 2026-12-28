#include "qSlicerDentalViewerModuleWidget.h"

#include <vtkMRMLScene.h>
#include <vtkMRMLDisplayableNode.h>
#include <vtkMRMLDisplayNode.h>

#include <qcheckbox.h>
#include <qvboxlayout.h>
#include <qdoublespinbox.h>

#include "vtkMRMLDentalViewerDisplayNode.h"
#include "vtkMRMLDentalViewerNode.h"

//-----------------------------------------------------------------------------
class qSlicerDentalViewerModuleWidgetPrivate
{
  Q_DECLARE_PUBLIC(qSlicerDentalViewerModuleWidget);

protected:
  qSlicerDentalViewerModuleWidget* const q_ptr;

public:
  qSlicerDentalViewerModuleWidgetPrivate(qSlicerDentalViewerModuleWidget& object);

  QCheckBox* ShowArchOverlayCheckbox{nullptr};
  QDoubleSpinBox* OverlayOpacitySpinbox{nullptr};
};

//-----------------------------------------------------------------------------
inline qSlicerDentalViewerModuleWidgetPrivate::qSlicerDentalViewerModuleWidgetPrivate(
  qSlicerDentalViewerModuleWidget& object)
  : q_ptr(&object)
{
}

//-----------------------------------------------------------------------------
qSlicerDentalViewerModuleWidget::qSlicerDentalViewerModuleWidget(QWidget* parent)
  : Superclass(parent)
  , d_ptr(new qSlicerDentalViewerModuleWidgetPrivate(*this))
{
}

//-----------------------------------------------------------------------------
qSlicerDentalViewerModuleWidget::~qSlicerDentalViewerModuleWidget() = default;

//-----------------------------------------------------------------------------
void qSlicerDentalViewerModuleWidget::setMRMLScene(vtkMRMLScene* scene)
{
  this->exit();
  this->Superclass::setMRMLScene(scene);
  if (scene)
  {
    this->setup();
  }
  // Re-sync widget state from the currently selected display node.
  if (vtkMRMLDisplayableNode* displayable = this->node() ?
        dynamic_cast<vtkMRMLDisplayableNode*>(this->node()) : nullptr)
  {
    vtkMRMLDisplayNode* displayNode = displayable->GetDisplayNode();
    this->updateWidgetStateFromDisplayNode(
      dynamic_cast<vtkMRMLDentalViewerDisplayNode*>(displayNode));
  }
}

//-----------------------------------------------------------------------------
void qSlicerDentalViewerModuleWidget::setup()
{
  this->Superclass::setup();

  Q_D(qSlicerDentalViewerModuleWidget);

  d->ShowArchOverlayCheckbox = new QCheckBox(tr("Show arch overlay"), this);
  d->OverlayOpacitySpinbox = new QDoubleSpinBox(this);
  d->OverlayOpacitySpinbox->setRange(0.0, 1.0);
  d->OverlayOpacitySpinbox->setSingleStep(0.05);
  d->OverlayOpacitySpinbox->setDecimals(2);
  d->OverlayOpacitySpinbox->setValue(0.8);

  QVBoxLayout* layout = new QVBoxLayout(this);
  layout->addWidget(d->ShowArchOverlayCheckbox);
  layout->addWidget(d->OverlayOpacitySpinbox);
  layout->addStretch();
  this->setLayout(layout);

  connect(d->ShowArchOverlayCheckbox, &QCheckBox::toggled, this, [this](bool checked)
    {
      if (auto* displayable = this->node() ? dynamic_cast<vtkMRMLDisplayableNode*>(this->node()) : nullptr)
      {
        if (auto* displayNode =
              dynamic_cast<vtkMRMLDentalViewerDisplayNode*>(displayable->GetDisplayNode()))
        {
          displayNode->SetShowArchOverlay(checked);
        }
      }
    });

  connect(d->OverlayOpacitySpinbox, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double value)
    {
      if (auto* displayable = this->node() ? dynamic_cast<vtkMRMLDisplayableNode*>(this->node()) : nullptr)
      {
        if (auto* displayNode =
              dynamic_cast<vtkMRMLDentalViewerDisplayNode*>(displayable->GetDisplayNode()))
        {
          displayNode->SetOverlayOpacity(value);
        }
      }
    });
}

//-----------------------------------------------------------------------------
void qSlicerDentalViewerModuleWidget::enter()
{
  this->Superclass::enter();
}

//-----------------------------------------------------------------------------
void qSlicerDentalViewerModuleWidget::exit()
{
  Q_D(qSlicerDentalViewerModuleWidget);
  delete d->ShowArchOverlayCheckbox;
  d->ShowArchOverlayCheckbox = nullptr;
  delete d->OverlayOpacitySpinbox;
  d->OverlayOpacitySpinbox = nullptr;
  this->Superclass::exit();
}

//-----------------------------------------------------------------------------
void qSlicerDentalViewerModuleWidget::updateWidgetStateFromDisplayNode(vtkMRMLDentalViewerDisplayNode* displayNode)
{
  Q_D(qSlicerDentalViewerModuleWidget);
  if (!displayNode)
  {
    return;
  }
  const bool showOverlay = displayNode->GetShowArchOverlay();
  const double opacity = displayNode->GetOverlayOpacity();
  QSignalBlocker overlayBlocker(d->ShowArchOverlayCheckbox);
  QSignalBlocker opacityBlocker(d->OverlayOpacitySpinbox);
  d->ShowArchOverlayCheckbox->setChecked(showOverlay);
  d->OverlayOpacitySpinbox->setValue(opacity);
}