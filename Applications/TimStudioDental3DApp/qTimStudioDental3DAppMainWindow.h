/*==============================================================================

  Copyright (c) Kitware, Inc.

  See http://www.slicer.org/copyright/copyright.txt for details.

  Unless required by applicable law or agreed to in writing, software
  distributed under the License is distributed on an "AS IS" BASIS,
  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
  See the License for the specific language governing permissions and
  limitations under the License.

  This file was originally developed by Julien Finet, Kitware, Inc.
  and was partially funded by NIH grant 3P41RR013218-12S1

==============================================================================*/

#ifndef __qTimStudioDental3DAppMainWindow_h
#define __qTimStudioDental3DAppMainWindow_h

// TimStudioDental3D includes
#include "qTimStudioDental3DAppExport.h"
class qTimStudioDental3DAppMainWindowPrivate;

// Slicer includes
#include "qSlicerMainWindow.h"

class Q_TIMSTUDIODENTAL3D_APP_EXPORT qTimStudioDental3DAppMainWindow : public qSlicerMainWindow
{
  Q_OBJECT
public:
  typedef qSlicerMainWindow Superclass;

  qTimStudioDental3DAppMainWindow(QWidget *parent=0);
  virtual ~qTimStudioDental3DAppMainWindow();

public slots:
  void on_HelpAboutTimStudioDental3DAppAction_triggered();

protected:
  qTimStudioDental3DAppMainWindow(qTimStudioDental3DAppMainWindowPrivate* pimpl, QWidget* parent);

private:
  Q_DECLARE_PRIVATE(qTimStudioDental3DAppMainWindow);
  Q_DISABLE_COPY(qTimStudioDental3DAppMainWindow);
};

#endif
