# Plugin vs EPROM / earlier notes (the plugin wins)

- TVA velocity headroom: plugin = (25*|range-50|)>>4, velocity 100 neutral at every range; ROM v1.06 0x09C4 = 1.5*|d|. Plugin kept (1596a83).
- Pulse width: the plugin's square partial carries DC (-0.09..-0.11 full scale at PW 50..90), the engine none. Not copied (inaudible, costs headroom); the regress level metric reads it as up to -5 dB on PW-heavy patches (Mistral Drone).
- TVA level 0 sounds: a held chip-zero level keeps sounding and falls at the byte's release rate (27ba6d7, e6d2f53), where the ROM path read as silence.
- dsynkant's PW law conflicts with the plugin; plugin kept (coordinator note).
