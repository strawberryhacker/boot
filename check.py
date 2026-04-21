import sys

def analyze_srec(filename):
    memory = {}

    with open(filename, 'r') as f:
        for line in f:
            line = line.strip()
            if not line or not line.startswith('S'):
                continue

            rec_type = line[1]
            if rec_type in '0123456789':  # S0-S9
                # Skip header/trailer records
                if rec_type in '09':
                    continue

                # Determine address length
                addr_len = {'1': 4, '2': 6, '3': 8}.get(rec_type, None)
                if not addr_len:
                    continue

                # Byte count field (first byte)
                byte_count = int(line[2:4], 16)

                # Address
                addr = int(line[4:4+addr_len], 16)

                # Data
                data_start = 4 + addr_len
                data_end = 2 + 2*byte_count - 2  # subtract checksum byte
                data_hex = line[data_start:data_end]
                for i in range(0, len(data_hex), 2):
                    memory[addr] = int(data_hex[i:i+2], 16)
                    addr += 1

    total_bytes = len(memory)
    non_zero_bytes = sum(1 for v in memory.values() if v != 0)

    print(f"Total loadable bytes: {total_bytes}")
    print(f"Non-zero (initialized) bytes: {non_zero_bytes}")

# Example usage
analyze_srec('data/srec/vstx50.srec')