#include "vtkMRMLDentalViewerDisplayNode.h"

#include <vtkIndent.h>
#include <vtkMath.h>
#include <vtkStringMatch.h>

#include <cstdio>

//-----------------------------------------------------------------------------
vtkStandardNewMacro(vtkMRMLDentalViewerDisplayNode);

//-----------------------------------------------------------------------------
vtkMRMLDentalViewerDisplayNode::vtkMRMLDentalViewerDisplayNode()
{
  this->ShowArchOverlay = true;
  this->OverlayOpacity = 0.8;
}

//-----------------------------------------------------------------------------
vtkMRMLDentalViewerDisplayNode::~vtkMRMLDentalViewerDisplayNode() = default;

//-----------------------------------------------------------------------------
void vtkMRMLDentalViewerDisplayNode::SetOverlayOpacity(double opacity)
{
  if (opacity < 0.0)
  {
    opacity = 0.0;
  }
  if (opacity > 1.0)
  {
    opacity = 1.0;
  }
  if (vtkMath::NearlyEqual(this->OverlayOpacity, opacity))
  {
    return;
  }
  this->OverlayOpacity = opacity;
  this->InvokeCustomModifiedEvent(vtkCommand::ModifiedEvent);
  this->Modified();
}

//-----------------------------------------------------------------------------
void vtkMRMLDentalViewerDisplayNode::ReadXMLAttributes(const char** atts)
{
  // Let the base class read the standard display node attributes first.
  this->Superclass::ReadXMLAttributes(atts);

  // Read custom display node attributes.
  while (*atts)
  {
    if (vtkStringMatch(*atts, "ShowArchOverlay="))
    {
      int value = 1;
      sscanf(*atts, "ShowArchOverlay=%d", &value);
      this->ShowArchOverlay = (value != 0);
    }
    else if (vtkStringMatch(*atts, "OverlayOpacity="))
    {
      double value = this->OverlayOpacity;
      sscanf(*atts, "OverlayOpacity=%lf", &value);
      this->SetOverlayOpacity(value);
    }
    ++atts;
  }
}

//-----------------------------------------------------------------------------
void vtkMRMLDentalViewerDisplayNode::WriteXML(ostream& of, int indent) const
{
  this->Superclass::WriteXML(of, indent);
  vtkIndent ind(indent);
  of << ind << " ShowArchOverlay=\"" << (this->ShowArchOverlay ? 1 : 0) << "\"";
  of << ind << " OverlayOpacity=\"" << this->OverlayOpacity << "\"";
}

//-----------------------------------------------------------------------------
void vtkMRMLDentalViewerDisplayNode::Copy(vtkMRMLNode* node)
{
  if (!node)
  {
    return;
  }
  vtkMRMLDentalViewerDisplayNode* castNode = dynamic_cast<vtkMRMLDentalViewerDisplayNode*>(node);
  if (!castNode)
  {
    return;
  }
  this->Superclass::Copy(node);
  this->ShowArchOverlay = castNode->ShowArchOverlay;
  this->SetOverlayOpacity(castNode->OverlayOpacity);
}

//-----------------------------------------------------------------------------
void vtkMRMLDentalViewerDisplayNode::PrintSelf(ostream& os, vtkIndent indent)
{
  this->Superclass::PrintSelf(os, indent);
  os << indent << "ShowArchOverlay: " << (this->ShowArchOverlay ? "true" : "false") << "\n";
  os << indent << "OverlayOpacity: " << this->OverlayOpacity << "\n";
}