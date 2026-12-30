#include "vtkMRMLDentalViewerNode.h"

#include <vtkIndent.h>
#include <vtkObjectFactory.h>

#include <cstdio>
#include <cstring>

namespace
{
// True when the attribute token starts with the given "Name=" prefix.
bool starts_with(const char* atts, const char* prefix)
{
  return atts && std::strncmp(atts, prefix, std::strlen(prefix)) == 0;
}
} // namespace

//-----------------------------------------------------------------------------
vtkStandardNewMacro(vtkMRMLDentalViewerNode);

vtkMRMLNode* vtkMRMLDentalViewerNode::CreateNodeInstance()
{
  return vtkMRMLDentalViewerNode::New();
}

//-----------------------------------------------------------------------------
vtkMRMLDentalViewerNode::vtkMRMLDentalViewerNode()
{
  this->InitDefaultValues();
}

//-----------------------------------------------------------------------------
vtkMRMLDentalViewerNode::~vtkMRMLDentalViewerNode()
{
  this->SetActiveVolumeName(nullptr);
}

//-----------------------------------------------------------------------------
void vtkMRMLDentalViewerNode::InitDefaultValues()
{
  this->ShowArchCenterline = false;
  this->ShowNervePath = false;
  this->WindowWidth = 1500.0;
  this->WindowLevel = 300.0;
  this->ActiveVolumeName = nullptr;
}

//-----------------------------------------------------------------------------
void vtkMRMLDentalViewerNode::ReadXMLAttributes(const char** atts)
{
  // Let the base class read the standard node attributes first.
  this->Superclass::ReadXMLAttributes(atts);

  // Read custom node attributes.
  while (*atts)
  {
    if (starts_with(*atts, "ShowArchCenterline="))
    {
      int value = 0;
      sscanf(*atts, "ShowArchCenterline=%d", &value);
      this->ShowArchCenterline = (value != 0);
    }
    else if (starts_with(*atts, "ShowNervePath="))
    {
      int value = 0;
      sscanf(*atts, "ShowNervePath=%d", &value);
      this->ShowNervePath = (value != 0);
    }
    else if (starts_with(*atts, "WindowWidth="))
    {
      double value = this->WindowWidth;
      sscanf(*atts, "WindowWidth=%lf", &value);
      this->WindowWidth = value;
    }
    else if (starts_with(*atts, "WindowLevel="))
    {
      double value = this->WindowLevel;
      sscanf(*atts, "WindowLevel=%lf", &value);
      this->WindowLevel = value;
    }
    else if (starts_with(*atts, "ActiveVolumeName="))
    {
      const char* value = *atts + std::strlen("ActiveVolumeName=");
      this->SetActiveVolumeName(value);
    }
    ++atts;
  }
}

//-----------------------------------------------------------------------------
void vtkMRMLDentalViewerNode::WriteXML(ostream& of, int indent)
{
  this->Superclass::WriteXML(of, indent);
  vtkIndent ind(indent);
  of << ind << " ShowArchCenterline=\"" << (this->ShowArchCenterline ? 1 : 0) << "\"";
  of << ind << " ShowNervePath=\"" << (this->ShowNervePath ? 1 : 0) << "\"";
  of << ind << " WindowWidth=\"" << this->WindowWidth << "\"";
  of << ind << " WindowLevel=\"" << this->WindowLevel << "\"";
  if (this->ActiveVolumeName)
  {
    of << ind << " ActiveVolumeName=\"" << this->ActiveVolumeName << "\"";
  }
}

//-----------------------------------------------------------------------------
void vtkMRMLDentalViewerNode::Copy(vtkMRMLNode* node)
{
  if (!node)
  {
    return;
  }
  vtkMRMLDentalViewerNode* castNode = dynamic_cast<vtkMRMLDentalViewerNode*>(node);
  if (!castNode)
  {
    return;
  }
  this->Superclass::Copy(node);
  this->ShowArchCenterline = castNode->ShowArchCenterline;
  this->ShowNervePath = castNode->ShowNervePath;
  this->WindowWidth = castNode->WindowWidth;
  this->WindowLevel = castNode->WindowLevel;
  this->SetActiveVolumeName(castNode->GetActiveVolumeName());
}

//-----------------------------------------------------------------------------
void vtkMRMLDentalViewerNode::PrintSelf(ostream& os, vtkIndent indent)
{
  this->Superclass::PrintSelf(os, indent);
  os << indent << "ShowArchCenterline: " << (this->ShowArchCenterline ? "true" : "false") << "\n";
  os << indent << "ShowNervePath: " << (this->ShowNervePath ? "true" : "false") << "\n";
  os << indent << "WindowWidth: " << this->WindowWidth << "\n";
  os << indent << "WindowLevel: " << this->WindowLevel << "\n";
  os << indent << "ActiveVolumeName: " << (this->ActiveVolumeName ? this->ActiveVolumeName : "(none)") << "\n";
}