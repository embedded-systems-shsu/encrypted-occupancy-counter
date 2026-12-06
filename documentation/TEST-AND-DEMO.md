# Tests and demo stuff

Some things we can check during our final testing and show in the demo. We'll use our actual results and pictures for the report.

| Test | Expected behavior |
|---|---|
| Reset both boards with clear beams | Occupancy 0 |
| Two entries, two exits | 0 -> 1 -> 2 -> 1 -> 0, with different sounds |
| Exit at 0 | Occupancy stays at 0 |
| Hold a beam blocked, clear it, then block it again | One count per blockage |
| Wait more than 10 seconds at normal occupancy | Moving dashes in last direction |
| Temporarily set capacity to 10 | Warning at 9, FULL at 10, warning clears below 8 |
| Send the same exit total again | Occupancy stays the same |
| Miss an exit packet, then receive a newer total | All new exits counted once |
| 20 entries and 20 exits | 20 then 0 |
| Authentication and key exchange | Both boards verify the exchange |
| Encrypted count with valid tag | Count updates and ACK is received |
| Wrong key, changed tag or replay | Message rejected or ignored without changing occupancy |
| Encrypted sound update | New sound plays |
| Corrupted or incomplete sound update | Previous sound retained |

For the video demo we can show the setup, entry/exit counting, FULL/idle display, authentication and encrypted messages, and the sound update. The live demo is separate from the recorded video.
