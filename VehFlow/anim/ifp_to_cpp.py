"""Converte arquivo .ifp para array C++ (estilo bikepush_ifp.cpp)."""
import sys
from pathlib import Path

def ifp_to_cpp(ifp_path, var_name, output_path):
    p = Path(ifp_path)
    data = p.read_bytes()
    
    lines = []
    lines.append(f'// {p.name} - gerado automaticamente')
    lines.append(f'// {len(data)} bytes')
    lines.append(f'const unsigned char {var_name}[] = {{')
    
    # Formatar em linhas de 16 bytes
    for i in range(0, len(data), 16):
        chunk = data[i:i+16]
        hex_vals = ', '.join(f'0x{b:02x}' for b in chunk)
        lines.append(f'    {hex_vals},')
    
    lines.append('};')
    lines.append(f'const unsigned int {var_name}_len = {len(data)};')
    lines.append('')
    
    Path(output_path).write_text('\n'.join(lines))
    print(f'Gerado: {output_path} ({len(data)} bytes)')

if __name__ == '__main__':
    ifp_to_cpp('carpush.ifp', 'carpush_ifp', '../carpush_ifp.cpp')
    ifp_to_cpp('carflip.ifp', 'carflip_ifp', '../carflip_ifp.cpp')
    print('Done!')