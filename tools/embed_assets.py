
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parent.parent
BUILD = ROOT / "build"
ASSETS = ROOT / "assets"

FILES = [
    ("Velora.sprx", "g_velora_sprx"),
    ("Velora.zip", "g_velora_zip"),
]

def write_array(output, symbol, data):
    output.write(f"extern const unsigned char {symbol}[] = {{\n")

    for i in range(0, len(data), 16):
        chunk = data[i:i + 16]
        values = ", ".join(f"0x{byte:02X}" for byte in chunk)
        output.write(f"    {values},\n")

    output.write("};\n")
    output.write(
        f"extern const unsigned int {symbol}_size = "
        f"sizeof({symbol});\n\n"
    )

def main():
    BUILD.mkdir(parents=True, exist_ok=True)

    output_path = BUILD / "embedded_assets.cpp"

    with output_path.open("w", encoding="utf-8") as output:
        output.write('#include "embedded_assets.h"\n\n')

        for filename, symbol in FILES:
            path = ASSETS / filename

            if not path.is_file():
                print(f"Arquivo ausente: {path}")
                return 1

            data = path.read_bytes()

            if not data:
                print(f"Arquivo vazio: {path}")
                return 1

            write_array(output, symbol, data)
            print(f"Incorporado: {filename} ({len(data)} bytes)")

    print("Arquivos incorporados com sucesso.")
    return 0

if __name__ == "__main__":
    sys.exit(main())
  
