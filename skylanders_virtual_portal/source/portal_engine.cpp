#include "portal_engine.hpp"
#include <cstring>

namespace SkylandersPortal {

PortalEngine::PortalEngine(FigureLoader& loader) : _loader(loader) {}

void PortalEngine::SetEnabled(bool enabled) {
    _enabled = enabled;
    if (!enabled) {
        _portalActivated = false;
    } else if (_loader.IsLoaded()) {
        _justChanged = true;
    }
}

void PortalEngine::NotifyFigurePlaced() {
    _justChanged = true;
}

void PortalEngine::NotifyFigureRemoved() {
    _justChanged = true;
}

void PortalEngine::BuildStatusPacket(std::array<u8, PORTAL_PACKET_SIZE>& outStatus) {
    outStatus.fill(0);
    outStatus[0] = 'S'; // 0x53

    if (_enabled && _loader.IsLoaded()) {
        // Bit 0: figura presente en el slot 0.
        // Bit 1 (0x02) indica evento transitorio de colocación/retirada cuando cambia.
        outStatus[1] = _justChanged ? 0x03 : 0x01;
    } else {
        outStatus[1] = _justChanged ? 0x02 : 0x00;
    }
    _justChanged = false;

    outStatus[5] = _sequenceCounter++;
    outStatus[6] = _portalActivated ? 0x01 : 0x00;
}

bool PortalEngine::HandleCommandPacket(const u8* cmd32, std::array<u8, PORTAL_PACKET_SIZE>& outResponse) {
    if (!cmd32 || !_enabled) {
        return false;
    }

    outResponse.fill(0);
    const u8 opcode = cmd32[0];

    switch (opcode) {
        case 'R': // 0x52 - Ready / Reset
            outResponse[0] = 'R';
            outResponse[1] = 0x02;
            outResponse[2] = 0x18; // Identificador genérico de portal inalámbrico
            return true;

        case 'A': // 0x41 - Activate
            _portalActivated = (cmd32[1] != 0);
            outResponse[0] = 'A';
            outResponse[1] = cmd32[1];
            outResponse[2] = 0xFF;
            outResponse[3] = 0x00;
            return true;

        case 'S': // 0x53 - Status poll
            BuildStatusPacket(outResponse);
            return true;

        case 'Q': { // 0x51 - Query 16-byte MIFARE block
            const u8 slot = cmd32[1] & 0x0F;
            const u8 block = cmd32[2];
            outResponse[0] = 'Q';
            if (slot == 0 && _loader.IsLoaded() && block < BLOCK_COUNT) {
                outResponse[1] = 0x10; // Éxito en lectura del slot 0
                outResponse[2] = block;
                _loader.ReadBlock(block, &outResponse[3]);
            } else {
                outResponse[1] = 0x00; // Sin figura / bloque inválido
                outResponse[2] = block;
            }
            return true;
        }

        case 'W': { // 0x57 - Write 16-byte block (solo en RAM, sin tocar el dump en SD)
            const u8 slot = cmd32[1] & 0x0F;
            const u8 block = cmd32[2];
            outResponse[0] = 'W';
            if (slot == 0 && _loader.IsLoaded() && _loader.WriteBlockRamOnly(block, &cmd32[3])) {
                outResponse[1] = 0x10;
            } else {
                outResponse[1] = 0x00;
            }
            outResponse[2] = block;
            return true;
        }

        case 'C': // 0x43 - Color LED del portal (sin respuesta obligatoria)
        case 'L': // 0x4C - Light / Side LEDs
        case 'J': // 0x4A - Audio / Trap Team speaker (no usado en 3DS IR)
            return false;

        default:
            return false;
    }
}

} // namespace SkylandersPortal
