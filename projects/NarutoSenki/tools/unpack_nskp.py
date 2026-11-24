#!/usr/bin/env python3
"""
NSKP Unpacker for Naruto Senki (NSK1 / ZxAkito Engine Packs).
Automatically extracts and decrypts assets from game_*.nskp packages using AES-256-CTR and Deflate.
"""

import os
import sys
import struct
import zlib
import zipfile
from Crypto.Cipher import AES
from Crypto.Util import Counter

# AES-256 Key extracted from libnaruto_senki.so
AES_KEY = bytes.fromhex("56fba0d3c4aa57c25efb792d3c609373d2f335e82ed7cc867765e3bfcf04d6c2")

def unpack_nskp_from_apk(apk_path: str, output_dir: str):
    print(f"[*] Opening APK: {apk_path}")
    print(f"[*] Output destination: {output_dir}")
    os.makedirs(output_dir, exist_ok=True)
    
    with zipfile.ZipFile(apk_path, "r") as z:
        pack_names = [f"game_{i:02d}.nskp" for i in range(10)]
        found_packs = [name for name in pack_names if f"assets/{name}" in z.namelist()]
        
        if not found_packs:
            print("[-] No game_*.nskp packages found in assets/")
            return
            
        print(f"[*] Found {len(found_packs)} NSKP pack(s): {', '.join(found_packs)}")
        
        total_files = 0
        for pack_name in found_packs:
            raw_data = z.read(f"assets/{pack_name}")
            magic = raw_data[:4]
            if magic != b"NSK1":
                print(f"[-] Skipping {pack_name}: invalid magic {magic}")
                continue
                
            version, num_entries, header_val = struct.unpack_from("<III", raw_data, 4)
            data_start = header_val
            print(f"[*] Unpacking {pack_name} (v{version}, {num_entries} entries)...")
            
            pos = 16
            for _ in range(num_entries):
                name_len = struct.unpack_from("<H", raw_data, pos)[0]
                pos += 2
                entry_name = raw_data[pos : pos + name_len].decode("utf-8", "ignore")
                pos += name_len
                offset, comp_size, uncomp_size = struct.unpack_from("<III", raw_data, pos)
                pos += 12
                iv = raw_data[pos : pos + 16]
                pos += 16
                
                enc_data = raw_data[data_start + offset : data_start + offset + comp_size]
                
                # AES-256-CTR Decryption
                iv_int = int.from_bytes(iv, "big")
                ctr = Counter.new(128, initial_value=iv_int)
                cipher = AES.new(AES_KEY, AES.MODE_CTR, counter=ctr)
                dec_data = cipher.decrypt(enc_data)
                
                # Decompression (ZLIB / DEFLATE)
                if comp_size == uncomp_size:
                    file_payload = dec_data
                else:
                    try:
                        file_payload = zlib.decompress(dec_data, 15 + 32)
                    except Exception:
                        file_payload = dec_data
                
                out_file_path = os.path.join(output_dir, "assets", entry_name)
                os.makedirs(os.path.dirname(out_file_path), exist_ok=True)
                with open(out_file_path, "wb") as f_out:
                    f_out.write(file_payload)
                    
                total_files += 1

        print(f"[+] Successfully extracted {total_files} asset files to {output_dir}/assets")

if __name__ == "__main__":
    apk = sys.argv[1] if len(sys.argv) > 1 else "/Users/zero/Projects/NARSEN/raw_apks/NarutoSenki-v1.27-beta-4.apk"
    out = sys.argv[2] if len(sys.argv) > 2 else "/Users/zero/Projects/NARSEN/raw_assets/extracted_v1.27_beta4"
    unpack_nskp_from_apk(apk, out)
