// For compilers that support precompilation, includes "wx.h".
#include "wx/wxprec.h"

#include "SinaiaApp.h"
#include "SinaiaFrame.h"
#include "RemoteConsole.h"


bool MyApp::OnInit()
{
    // App/vendor name: lets wxConfig::Get() derive a persistent store location
    // (registry on Windows, INI in the user data dir on Linux). Must be set
    // before the frame is built, since MyFrame's ctor loads the favorites list.
    SetVendorName(wxT("Mango3D"));
    SetAppName(wxT("Sinaia"));

    wxInitAllImageHandlers();
    MyFrame* frame = new MyFrame(nullptr,
                                 wxID_ANY,
                                 wxT("Sinaia"),
                                 wxDefaultPosition,
                                 wxSize(800, 600));
    SetTopWindow(frame);
    // L'icone de la fenetre est posee par MyFrame lui-meme (SinaiaFrame.cpp),
    // depuis la ressource du .rc et en toutes ses tailles. Le SetIcon qui se
    // trouvait ici la REMPLACAIT par le seul XPM 32x32 -- il defaisait le travail
    // de la frame, et deux endroits se disputaient la meme decision.

    frame->Show();

    // Port de la console : 7777 par defaut, SINAIA_CONSOLE_PORT pour en changer.
    // Un autre programme peut deja ecouter sur 7777 (LycheeSlicer, par exemple) :
    // sous Windows, les deux liaisons reussissent et les connexions vont a
    // l'autre programme, sans erreur ni d'un cote ni de l'autre.
    unsigned short consolePort = 7777;
    wxString portText;
    if (wxGetEnv(wxT("SINAIA_CONSOLE_PORT"), &portText))
    {
        unsigned long value = 0;
        if (portText.ToULong(&value) && value > 0 && value <= 65535)
            consolePort = static_cast<unsigned short>(value);
    }
    RemoteConsole::Get().Start(consolePort, frame);

    return true;
}

int MyApp::OnExit()
{
    RemoteConsole::Get().Stop();
    return wxApp::OnExit();
}
