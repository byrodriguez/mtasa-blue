#include "StdInc.h"
#include "CEGUIWindowFactoryManager.h"
#include "CEGUIWindowFactory.h"
#include "elements/CEGUIStaticImage.h"

class CGUIStaticImageFactory : public CEGUI::WindowFactory
{
public:
    CGUIStaticImageFactory() : CEGUI::WindowFactory("CGUI/StaticImage") {}

    CEGUI::Window* createWindow(const CEGUI::String& name) override { return new CEGUI::StaticImage("CGUI/StaticImage", name); }

    void destroyWindow(CEGUI::Window* window) override { delete window; }
};

void RegisterCGUIWindowFactories()
{
    using namespace CEGUI;
    WindowFactoryManager& wfm = WindowFactoryManager::getSingleton();

    if (!wfm.isFactoryPresent("CGUI/StaticImage"))
        wfm.addFactory(new CGUIStaticImageFactory());
}
