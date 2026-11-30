#!/usr/bin/env python3
"""
strip_u2_nand.py - CAVE CV1000 u2 NAND Flash OOB Stripper for PS3 RSX VRAM

Strips the 16-byte Out-of-Band (OOB/ECC/spare) metadata from each 528-byte
physical sector in the Cave CV1000 'u2' NAND Flash dump (132 MB / 138,412,032 bytes)
to reconstruct the clean 128 MB (134,217,728 bytes) linear texture buffer.

The resulting 128 MB binary can be loaded directly into the PS3 RSX GDDR3
VRAM via libgcm, completely freeing up the 256 MB XDR main memory.

Sector Structure:
  - Physical Sector Size: 528 bytes
  - Payload Data Size:    512 bytes
  - OOB Spare Size:        16 bytes
  - Total Sectors:        262,144 (138,412,032 / 528)
  - Output Size:          134,217,728 bytes (262,144 * 512 = 128 MB)
"""

import os
import sys
import time
import zipfile
import hashlib

SECTOR_IN = 528
SECTOR_OUT = 512
OOB_SIZE = 16
TOTAL_SECTORS = 262144
EXPECTED_IN_SIZE = TOTAL_SECTORS * SECTOR_IN   # 138,412,032 bytes (132 MB)
EXPECTED_OUT_SIZE = TOTAL_SECTORS * SECTOR_OUT # 134,217,728 bytes (128 MB)

# Process in 2048-sector batches (~1 MB per I/O iteration)
BATCH_SECTORS = 2048
CHUNK_IN = SECTOR_IN * BATCH_SECTORS


def strip_u2_stream(f_in, f_out):
    total_in = 0
    total_out = 0
    sectors_processed = 0

    hasher_out = hashlib.sha256()

    while True:
        chunk = f_in.read(CHUNK_IN)
        if not chunk:
            break

        chunk_len = len(chunk)
        total_in += chunk_len
        n_sectors = chunk_len // SECTOR_IN

        if chunk_len % SECTOR_IN != 0:
            print(f"[WARN] Incomplete sector read at end of file: {chunk_len % SECTOR_IN} trailing bytes discarded.")

        # Fast memory slice extraction: take first 512 bytes of each 528 bytes
        clean_parts = [chunk[i * SECTOR_IN : i * SECTOR_IN + SECTOR_OUT] for i in range(n_sectors)]
        clean_data = b"".join(clean_parts)

        f_out.write(clean_data)
        hasher_out.update(clean_data)

        total_out += len(clean_data)
        sectors_processed += n_sectors

        percent = (sectors_processed / TOTAL_SECTORS) * 100.0
        sys.stdout.write(f"\r[STRIP] Progress: {percent:5.1f}% ({sectors_processed:,}/{TOTAL_SECTORS:,} sectors, {total_out/(1024*1024):.1f} MB)")
        sys.stdout.flush()

    sys.stdout.write("\n")
    return total_in, total_out, hasher_out.hexdigest()


def process_u2(input_path, output_path):
    print("=" * 65)
    print(" CAVE CV1000 u2 NAND Flash OOB Stripper (PS3 RSX VRAM Preprocessor)")
    print("=" * 65)
    print(f"Input:       {input_path}")
    print(f"Output:      {output_path}")

    os.makedirs(os.path.dirname(os.path.abspath(output_path)), exist_ok=True)
    t0 = time.time()

    is_zip = zipfile.is_zipfile(input_path)

    if is_zip:
        print("[INFO] Input is a ZIP archive, searching for 'u2' or 'ddpdfk_u2'...")
        with zipfile.ZipFile(input_path, "r") as z:
            target_name = None
            for name in ["ddpdfk_u2", "u2", "u2.bin"]:
                if name in z.namelist():
                    target_name = name
                    break
            if not target_name:
                raise FileNotFoundError(f"Could not find u2 ROM in {input_path}. Available files: {z.namelist()}")

            print(f"[INFO] Found {target_name} ({z.getinfo(target_name).file_size:,} bytes) inside archive.")
            with z.open(target_name) as f_in, open(output_path, "wb") as f_out:
                total_in, total_out, sha256_hash = strip_u2_stream(f_in, f_out)
    else:
        file_size = os.path.getsize(input_path)
        print(f"[INFO] Opening raw binary file ({file_size:,} bytes)...")
        with open(input_path, "rb") as f_in, open(output_path, "wb") as f_out:
            total_in, total_out, sha256_hash = strip_u2_stream(f_in, f_out)

    t1 = time.time()
    elapsed = max(0.001, t1 - t0)

    print("-" * 65)
    print(f"Raw NAND input size:     {total_in:,} bytes ({total_in / (1024*1024):.2f} MB)")
    print(f"Linear VRAM output size: {total_out:,} bytes ({total_out / (1024*1024):.2f} MB)")
    print(f"OOB Metadata stripped:   {total_in - total_out:,} bytes ({(total_in - total_out) / (1024*1024):.2f} MB)")
    print(f"Throughput:              {total_in / (1024*1024) / elapsed:.1f} MB/s (Completed in {elapsed:.2f}s)")
    print(f"Output SHA-256:          {sha256_hash}")

    if total_out == EXPECTED_OUT_SIZE:
        print("[SUCCESS] Output size is EXACTLY 128 MB (134,217,728 bytes).")
        print("[SUCCESS] Perfectly aligned for direct upload into PS3 RSX GDDR3 VRAM via libgcm!")
    else:
        print(f"[WARNING] Output size mismatch! Expected {EXPECTED_OUT_SIZE:,}, got {total_out:,}")
    print("=" * 65)


if __name__ == "__main__":
    in_path = sys.argv[1] if len(sys.argv) > 1 else "roms/ddpdfk.zip"
    out_path = sys.argv[2] if len(sys.argv) > 2 else "roms/ddpdfk/ddpdfk_vram_128m.bin"
    process_u2(in_path, out_path)
