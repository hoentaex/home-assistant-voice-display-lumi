#!/usr/bin/env python3
"""LUMI-CUSTOM: zeigt Gesichter nacheinander auf dem Geraet und misst sie.

Im Repo-Ordner starten, der API-Key kommt aus secrets.yaml:

    ~/.venvs/esphome-lumi/bin/python tools/measure_faces.py lumi-XXXXXX.local sleepy weather_snow

"verworfen" zaehlt die Warnungen "ring buffer": Die Aktivierungswort-Erkennung
hat Audiodaten verloren. Ziel ist 0, beim Wechsel sind 1 bis 2 ueblich.
"""
import argparse
import asyncio
import re
from collections import defaultdict

import yaml
from aioesphomeapi import APIClient, LogLevel

RATE = re.compile(r"(\w+): ([\d.]+) Takte/s, laengste Luecke (\d+)")


async def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("host")
    parser.add_argument("faces", nargs="+")
    parser.add_argument("--seconds", type=int, default=18)
    args = parser.parse_args()

    with open("secrets.yaml") as f:
        key = yaml.safe_load(f)["api_encryption_key"]
    client = APIClient(args.host, 6053, None, noise_psk=key)
    await client.connect(login=True)
    _, services = await client.list_entities_services()
    action = next(s for s in services if s.name == "set_emotion")

    current, dropped, rates = "", defaultdict(int), defaultdict(list)

    def on_log(msg):
        text = msg.message.decode(errors="replace")
        if "ring buffer" in text:
            dropped[current] += 1
        if m := RATE.search(text):
            rates[m[1]].append((float(m[2]), int(m[3])))

    client.subscribe_logs(on_log, log_level=LogLevel.LOG_LEVEL_INFO)
    await asyncio.sleep(2)
    for current in args.faces:
        result = client.execute_service(action, {"emotion": current, "duration_s": args.seconds})
        if asyncio.iscoroutine(result):
            await result
        await asyncio.sleep(args.seconds + 5)
        r = rates[current]
        speed = f"{min(a for a, _ in r):.0f}-{max(a for a, _ in r):.0f}" if r else "keine Messung"
        gap = max((b for _, b in r), default=0)
        print(f"{current:16} verworfen {dropped[current]}  Takte/s {speed}  laengste Luecke {gap} ms", flush=True)
    await client.disconnect()


asyncio.run(main())
