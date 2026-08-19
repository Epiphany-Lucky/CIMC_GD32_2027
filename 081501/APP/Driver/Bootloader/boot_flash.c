#include "boot_flash.h"

static void Boot_FlashClearFlags(void)//清除flash控制器状态标志位
{
    fmc_flag_clear(FMC_FLAG_END |FMC_FLAG_OPERR |FMC_FLAG_WPERR |FMC_FLAG_PGMERR |FMC_FLAG_PGSERR |FMC_FLAG_RDDERR);
}

static bool Boot_FlashIsRangeValid(uint32_t start_addr, uint32_t size)//检查地址合法 
{
    uint32_t end_addr;

    if (size == 0) 
		{
        return false;
    }

    if (start_addr < BL_FLASH_BASE_ADDR) 
		{
        return false;
    }

    end_addr = start_addr + size - 1;

    if (end_addr > BL_FLASH_END_ADDR) 
		{
        return false;
    }

    return true;
}

bool Boot_FlashErase(uint32_t start_addr, uint32_t size)//擦除从start_addr开始 长度size的地方
{
    uint32_t page_addr;
    uint32_t end_addr;

    if (!Boot_FlashIsRangeValid(start_addr, size))
		{
        return false;
    }

    page_addr = start_addr - (start_addr % BL_FLASH_PAGE_SIZE);
    end_addr = start_addr + size - 1;
    end_addr = end_addr - (end_addr % BL_FLASH_PAGE_SIZE);

    fmc_unlock();//解锁
    Boot_FlashClearFlags();//清除标志位

    while (page_addr <= end_addr) 
		{
        if (fmc_page_erase(page_addr) != FMC_READY)
				{
            fmc_lock();
            return false;
        }

        Boot_FlashClearFlags();
        page_addr += BL_FLASH_PAGE_SIZE;
    }//清空

    fmc_lock();//上锁

    return true;
}

bool Boot_FlashWrite(uint32_t start_addr, const uint8_t *data, uint32_t size)
{
    uint32_t write_addr;

    if (data == 0)
		{
        return false;
    }

    if (!Boot_FlashIsRangeValid(start_addr, size)) //不合法
		{
        return false;
    }

    write_addr = start_addr;

    fmc_unlock();
    Boot_FlashClearFlags();

    while (((write_addr & 3) == 0) && (size >= 4)) 
		{
        uint32_t word_data;

        word_data =  (uint32_t)data[0]| ((uint32_t)data[1] << 8)| ((uint32_t)data[2] << 16)| ((uint32_t)data[3] << 24);

        if (fmc_word_program(write_addr, word_data) != FMC_READY) 
				{
            fmc_lock();
            return false;
        }

        write_addr += 4;
        data += 4;
        size -= 4;
    }

    while (size > 0) 
		{
        if (fmc_byte_program(write_addr, *data) != FMC_READY)
				{
            fmc_lock();
            return false;
        }

        write_addr++;
        data++;
        size--;
    }

    Boot_FlashClearFlags();
    fmc_lock();

    return true;
}


