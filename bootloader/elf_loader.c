#include <elf_loader.h>
#include <crc.h>
#include <string.h>

//------------------------------------------------------------------------------
#define CLASS_32_BIT    1
#define DATA_LITTLE     1
#define ET_EXEC         2
#define EM_MICROBLACE   189
#define PT_LOAD         1
#define PHDR_MAX        32

//------------------------------------------------------------------------------
typedef uint16_t __attribute__((may_alias)) u16a;

//------------------------------------------------------------------------------
typedef struct __attribute__((packed))
{
	uint32_t elf_tag;
	uint32_t elf_size;
	uint32_t elf_hdr_crc;
	uint32_t elf_phdr_crc[PHDR_MAX];
	uint32_t elf_pdata_crc[PHDR_MAX];
	uint32_t crc;
} wrapper_t;

typedef struct __attribute__((packed))
{
	uint8_t    ident_magic[4];
	uint8_t    ident_class;
	uint8_t    ident_data;
	uint8_t    ident_version;
	uint8_t    ident_osabi;
	uint8_t    ident_abiversion;
	uint8_t    ident_pad[7];
	uint16_t   type;
	uint16_t   machine;
	uint32_t   version;
	uint32_t   entry;
	uint32_t   phoff;
	uint32_t   shoff;
	uint32_t   flags;
	uint16_t   ehsize;
	uint16_t   phentsize;
	uint16_t   phnum;
	uint16_t   shentsize;
	uint16_t   shnum;
	uint16_t   shstrndx;
} hdr_t;

typedef struct __attribute__((packed))
{
	uint32_t type;
	uint32_t offset;
	uint32_t vaddr;
	uint32_t paddr;
	uint32_t filesz;
	uint32_t memsz;
	uint32_t flags;
	uint32_t align;
} phdr_t;

//------------------------------------------------------------------------------
static const uint8_t g_ident_magic[4] = {0x7f, 0x45, 0x4c, 0x46};

//------------------------------------------------------------------------------
__attribute__((noinline))
static void norcpy(void* restrict dst, const void* restrict src, u32 size)
{
	uintptr_t from = (uintptr_t)src;
	uintptr_t to = (uintptr_t)dst;

	if (from & 1u)
	{
		u16 tmp = *(u16a*)(from & ~(uintptr_t)1u);
		*(u8*)to = (u8)(tmp >> 8);
		size--;
		from++;
		to++;
	}

	while (size >= 2)
	{
		*(u16a*)to = *(u16a*)from;
		size -= 2;
		from += 2;
		to += 2;
	}

	if (size & 1u)
	{
		u16 tmp = *(u16a*)from;
		*(u8*)to = (u8)tmp;
	}
}

//------------------------------------------------------------------------------
bool elf_load(const void* data, u32 size, const region_t* regions, int num_regions, u32* entry_addr)
{
	if (size < sizeof(wrapper_t))
		return false;

	wrapper_t wrap;
	norcpy(&wrap, data, sizeof(wrapper_t));

	// Validate wrapper
	{
		if (!crc32_verify(&wrap, sizeof(wrapper_t) - sizeof(u32), wrap.crc))
			return false;
		
		if (wrap.elf_tag != ELF_TAG)
			return false;
		
		if (size < sizeof(wrapper_t) + wrap.elf_size)
			return false;
	}

	const u8* elf_data = (const u8*)data + sizeof(wrapper_t);
	u32 elf_len = wrap.elf_size;

	if (elf_len < sizeof(hdr_t))
		return false;

	hdr_t hdr;
	norcpy(&hdr, elf_data, sizeof(hdr_t));

	// Validate ELF header
	{
		if (!crc32_verify(&hdr, sizeof(hdr_t), wrap.elf_hdr_crc))
			return false;
		
		if (memcmp(hdr.ident_magic, g_ident_magic, sizeof(g_ident_magic)))
			return false;
		
		if (hdr.ident_class != CLASS_32_BIT)
			return false;
		
		if (hdr.ident_data != DATA_LITTLE)
			return false;
		
		if (hdr.ident_version != 1)
			return false;
		
		if (hdr.type != ET_EXEC)
			return false;
		
		if (hdr.machine != EM_MICROBLACE)
			return false;
		
		if (hdr.version != 1)
			return false;
		
		if (hdr.phentsize != sizeof(phdr_t))
			return false;
		
		if (elf_len < hdr.phoff + hdr.phnum * hdr.phentsize)
			return false;
		
		if (hdr.phnum > PHDR_MAX)
			return false;
	}

	if (!region_check_address(regions, num_regions, hdr.entry))
		return false;

	*entry_addr = hdr.entry;

	int i;
	for (i = 0; i < hdr.phnum; i++)
	{
		phdr_t phdr;
		norcpy(&phdr, elf_data + hdr.phoff + (i * sizeof(phdr_t)), sizeof(phdr_t));

		// Validate program header
		{
			if (!crc32_verify(&phdr, sizeof(phdr_t), wrap.elf_phdr_crc[i]))
				return false;
			
			if (phdr.vaddr != phdr.paddr)
				return false;
			
			if (phdr.memsz < phdr.filesz)
				return false;
			
			if (elf_len < phdr.offset)
				return false;
			
			if (elf_len < phdr.offset + phdr.filesz)
				return false;
			
			if (phdr.align && (phdr.paddr % phdr.align))
    		return false;
		}

		if (!region_check_section(regions, num_regions, phdr.paddr, phdr.memsz))
			return false;

		const u8* data_src = elf_data + phdr.offset;
		u8* data_dst = (u8*)(uintptr_t)phdr.paddr;
		u32 data_len = phdr.filesz;

		u8* zero_dst = data_dst + data_len;
		u32 zero_len = phdr.memsz - data_len;

		norcpy(data_dst, data_src, data_len);
		memset(zero_dst, 0, zero_len);

		if (!crc32_verify(data_dst, data_len, wrap.elf_pdata_crc[i]))
			return false;
	}

	return true;
}
