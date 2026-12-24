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

// TimStudioDental3D includes
#include "qTimStudioDental3DAppMainWindow.h"
#include "qTimStudioDental3DAppMainWindow_p.h"

// Qt includes
#include <QLabel>

// Slicer includes
#include "qSlicerApplication.h"
#include "qSlicerAboutDialog.h"
#include "qSlicerMainWindow_p.h"

//-----------------------------------------------------------------------------
// qTimStudioDental3DAppMainWindowPrivate methods

qTimStudioDental3DAppMainWindowPrivate::qTimStudioDental3DAppMainWindowPrivate(qTimStudioDental3DAppMainWindow& object)
  : Superclass(object)
{
}

//-----------------------------------------------------------------------------
qTimStudioDental3DAppMainWindowPrivate::~qTimStudioDental3DAppMainWindowPrivate()
{
}

//-----------------------------------------------------------------------------
void qTimStudioDental3DAppMainWindowPrivate::init()
{
#if (QT_VERSION >= QT_VERSION_CHECK(5, 7, 0))
  QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif
  Q_Q(qTimStudioDental3DAppMainWindow);
  this->Superclass::init();
}

//-----------------------------------------------------------------------------
void qTimStudioDental3DAppMainWindowPrivate::setupUi(QMainWindow * mainWindow)
{
  //----------------------------------------------------------------------------
  // Add actions
  //----------------------------------------------------------------------------
  QAction* helpAboutSlicerAppAction = new QAction(mainWindow);
  helpAboutSlicerAppAction->setObjectName("HelpAboutTimStudioDental3DAppAction");
  helpAboutSlicerAppAction->setText(qTimStudioDental3DAppMainWindow::tr("About %1").arg(qSlicerApplication::application()->mainApplicationDisplayName()));

  //----------------------------------------------------------------------------
  // Calling "setupUi()" after adding the actions above allows the call
  // to "QMetaObject::connectSlotsByName()" done in "setupUi()" to
  // successfully connect each slot with its corresponding action.
  this->Superclass::setupUi(mainWindow);

  // Add Help Menu Action
  this->HelpMenu->addAction(helpAboutSlicerAppAction);

  //----------------------------------------------------------------------------
  // Configure
  //----------------------------------------------------------------------------
  mainWindow->setWindowIcon(QIcon(":/Icons/Medium/DesktopIcon.png"));

  QLabel* logoLabel = new QLabel();
  logoLabel->setObjectName("TimStudioBrand");
  logoLabel->setText(qTimStudioDental3DAppMainWindow::tr("TimStudio Dental 3D"));
  logoLabel->setStyleSheet("font-weight: 600; font-size: 14px; padding: 8px 12px;");
  this->PanelDockWidget->setTitleBarWidget(logoLabel);

  // Hide the menus
  //this->menubar->setVisible(false);
  //this->FileMenu->setVisible(false);
  //this->EditMenu->setVisible(false);
  //this->ViewMenu->setVisible(false);
  //this->LayoutMenu->setVisible(false);
  //this->HelpMenu->setVisible(false);
}

//-----------------------------------------------------------------------------
// qTimStudioDental3DAppMainWindow methods

//-----------------------------------------------------------------------------
qTimStudioDental3DAppMainWindow::qTimStudioDental3DAppMainWindow(QWidget* windowParent)
  : Superclass(new qTimStudioDental3DAppMainWindowPrivate(*this), windowParent)
{
  Q_D(qTimStudioDental3DAppMainWindow);
  d->init();
}

//-----------------------------------------------------------------------------
qTimStudioDental3DAppMainWindow::qTimStudioDental3DAppMainWindow(
  qTimStudioDental3DAppMainWindowPrivate* pimpl, QWidget* windowParent)
  : Superclass(pimpl, windowParent)
{
  // init() is called by derived class.
}

//-----------------------------------------------------------------------------
qTimStudioDental3DAppMainWindow::~qTimStudioDental3DAppMainWindow()
{
}

//-----------------------------------------------------------------------------
void qTimStudioDental3DAppMainWindow::on_HelpAboutTimStudioDental3DAppAction_triggered()
{
  qSlicerAboutDialog about(this);
  about.setLogo(QPixmap(":/Logo.png"));
  about.exec();
}
