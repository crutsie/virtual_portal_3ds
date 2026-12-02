#pragma once
#include "figure_loader.hpp"
#include <array>

namespace SkylandersPortal {

constexpr std::size_t PORTAL_PACKET_SIZE = 32;

// Máquina de estados lógica del Portal of Power (comandos R, A, S, Q, W, C).
// Nota: La encapsulación física en 3DS usa infrarrojos (ir:u / ir:USER),
// distinta al transporte USB HID de Wii U (re_nsyshid).
class PortalEngine {
public:
    explicit PortalEngine(FigureLoader& loader);

    void SetEnabled(bool enabled);
    bool IsEnabled() const { return _enabled; }

    void NotifyFigurePlaced();
    void NotifyFigureRemoved();

    // Procesa un paquete lógico de 32 bytes enviado por el juego y genera
    // la respuesta de 32 bytes correspondiente en outResponse.
    // Devuelve true si debe emitirse una respuesta al juego.
    bool HandleCommandPacket(const u8* cmd32, std::array<u8, PORTAL_PACKET_SIZE>& outResponse);

    // Construye un paquete de estado periódico ('S') indicando presencia/cambio de figura.
    void BuildStatusPacket(std::array<u8, PORTAL_PACKET_SIZE>& outStatus);

private:
    FigureLoader& _loader;
    bool _enabled = false;
    bool _portalActivated = false;
    u8 _sequenceCounter = 0;
    bool _justChanged = false;
};

} // namespace SkylandersPortal
