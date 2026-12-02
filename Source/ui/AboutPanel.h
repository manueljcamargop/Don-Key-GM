#pragma once

#include "Widgets.h"

namespace mj
{

/** Ventana "Acerca de y licencias": autor, versión, licencia AGPLv3 (con enlace
    al código fuente) y créditos de los componentes de terceros.
    Se muestra encima de la interfaz; clic fuera de la tarjeta o en Cerrar la oculta. */
class AboutPanel : public juce::Component
{
public:
    AboutPanel();

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

    static constexpr const char* sourceUrl  = "https://github.com/manueljcamargop/Don-Key-GM";
    static constexpr const char* licenseUrl = "https://www.gnu.org/licenses/agpl-3.0.html";

private:
    juce::Rectangle<int> cardBounds() const;

    FlatButton sourceButton, licenseButton, closeButton;
    juce::TextEditor body;
};

} // namespace mj
