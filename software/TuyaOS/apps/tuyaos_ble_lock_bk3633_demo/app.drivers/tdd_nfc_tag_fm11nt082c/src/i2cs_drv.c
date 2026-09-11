#include "tdd_nfc_tag_fm11nt082c.h"
#if (configUSE_SOFT_IIC)

#if BLE_PLATFORM_BK3633   //BK3633
#include "gpio.h"
#include "user_config.h"

#define SCLK 0X02
#define SDAT 0X03

#define SCL0_HIGH()		  gpio_set(SCLK,1)
#define SCL0_LOW()		  gpio_set(SCLK,0)
#define SDA0_HIGH()		  gpio_set(SDAT,1)
#define SDA0_LOW()		  gpio_set(SDAT,0)
#define SDA0_SetInput()	  gpio_config(SDAT,INPUT,PULL_HIGH)
#define SDA0_SetOutput()  gpio_config(SDAT,OUTPUT,PULL_HIGH)
#define SDA0_READ()		  gpio_get_input(SDAT)
#elif BLE_PLATFORM_FR801X   //FR8018
#include "driver_pmu.h"

#define SCL0_HIGH()		  pmu_set_gpio_value(GPIO_PORT_D, CO_BIT(GPIO_BIT_0), 1)
#define SCL0_LOW()		  pmu_set_gpio_value(GPIO_PORT_D, CO_BIT(GPIO_BIT_0), 0)
#define SDA0_HIGH()		  pmu_set_gpio_value(GPIO_PORT_D, CO_BIT(GPIO_BIT_1), 1)
#define SDA0_LOW()		  pmu_set_gpio_value(GPIO_PORT_D, CO_BIT(GPIO_BIT_1), 0)
#define SDA0_SetInput()	  do { \
                            pmu_set_pin_dir(GPIO_PORT_D, CO_BIT(GPIO_BIT_1), GPIO_DIR_IN); \
                            pmu_set_pin_pull(GPIO_PORT_D, CO_BIT(GPIO_BIT_1), true); \
                            } while (0)

#define SDA0_SetOutput()  pmu_set_pin_dir(GPIO_PORT_D, CO_BIT(GPIO_BIT_1), GPIO_DIR_OUT)
#define SDA0_READ()		  pmu_get_gpio_value(GPIO_PORT_D, GPIO_BIT_1)
#elif BLE_PLATFORM_GR551X
#include "app_io.h"
//SDA M4
//SCL M3
#define SCL0_HIGH()		    app_io_write_pin(APP_IO_TYPE_MSIO, APP_IO_PIN_3, 1)
#define SCL0_LOW()		    app_io_write_pin(APP_IO_TYPE_MSIO, APP_IO_PIN_3, 0)
#define SDA0_HIGH()		    app_io_write_pin(APP_IO_TYPE_MSIO, APP_IO_PIN_4, 1)
#define SDA0_LOW()		    app_io_write_pin(APP_IO_TYPE_MSIO, APP_IO_PIN_4, 0)
#define SDA0_SetInput()	    do { \
                                app_io_init_t io_init_param = { \
                                    .pin = APP_IO_PIN_4, \
                                    .mux = APP_IO_MUX_7, \
                                    .mode = APP_IO_MODE_INPUT, \
                                    .pull = APP_IO_PULLUP, \
                                }; \
                                app_io_init(APP_IO_TYPE_MSIO, &io_init_param); \
                                app_io_write_pin(APP_IO_TYPE_MSIO, APP_IO_PIN_4, 1); \
                            } while (0)

#define SDA0_SetOutput()  do { \
                            app_io_init_t io_init_param = { \
                                .pin = APP_IO_PIN_4, \
                                .mux = APP_IO_MUX_7, \
                                .mode = APP_IO_MODE_OUT_PUT, \
                                .pull = APP_IO_NOPULL, \
                            }; \
                            app_io_init(APP_IO_TYPE_MSIO, &io_init_param); \
                            app_io_write_pin(APP_IO_TYPE_MSIO, APP_IO_PIN_4, 1); \
                        } while (0)
#define SDA0_READ()		  app_io_read_pin(APP_IO_TYPE_MSIO, APP_IO_PIN_4)
#endif

static void delay(uint16_t dly_cnt)
{
    dly_cnt = dly_cnt+5;
	while(dly_cnt--);
	
}

static void i2cs_start()
{
	SDA0_HIGH();
	SCL0_HIGH();
	delay(10);
	SDA0_LOW();
	delay(10);
	SCL0_LOW();
}

static void i2cs_stop()
{
	SDA0_LOW();
	delay(3);
	SCL0_HIGH();
	SDA0_HIGH();
}

static uint8_t i2cs_tx_byte(uint8_t dat)
{
	uint8_t i;
	for(i=0;i<8;i++)
    {
		if(dat&0x80)
        {
			SDA0_HIGH();
		}
        else
        {
			SDA0_LOW();
		}
		delay(3);
		SCL0_HIGH();
		delay(3);
		SCL0_LOW();
		delay(3);
		dat<<=1;
	}
	SDA0_SetInput();
    delay(3);
	SCL0_HIGH();
	delay(3);
	i=SDA0_READ();
	
	SCL0_LOW();
	SDA0_SetOutput();
	return(i==0);
}

static uint8_t i2cs_rx_byte(char ack)
{
	uint8_t i;
	uint8_t r=0;
	SDA0_SetInput();
	delay(5);
	for(i=0;i<8;i++)
    {
		SCL0_HIGH();
		delay(5);
		r<<=1;
		if(SDA0_READ())
        {
			r|=1;
		}
		SCL0_LOW();
		delay(5);
	}
	SDA0_SetOutput();
	if(ack)
	    SDA0_LOW();
	else
		SDA0_HIGH();
	SCL0_HIGH();
	delay(5);
	SCL0_LOW();
	SDA0_SetInput();
	return(r);
}

void i2cs_drv_tx_data(uint8_t devAddr7,uint16_t addr,uint8_t*buf,uint16_t size)
{
	int i;
	i2cs_start();
    if(i2cs_tx_byte(devAddr7<<1)==0)
    {
		i2cs_stop();
		return;
	}
	if(i2cs_tx_byte((addr>>8) & 0xff)==0)
	{
		i2cs_stop();
		return;
	}
	if(i2cs_tx_byte(addr&0xff)==0)
	{
		i2cs_stop();
		return;
	}
	for(i=0;i<size;i++)
    {
		if(i2cs_tx_byte(*buf++)==0)
		{
			i2cs_stop();
			return;
		}
	}
	i2cs_stop();
}

void i2cs_drv_rx_data(uint8_t devAddr7,uint16_t addr,uint8_t*buf,uint16_t size)
{
	uint16_t i;
	i2cs_start();
	delay(10);
    if(i2cs_tx_byte(devAddr7<<1)==0)
	{
		i2cs_stop();
		return;
	}
	delay(10);
	if(i2cs_tx_byte((addr>>8)&0xff)==0)
	{
		i2cs_stop();
		return;
	}
	delay(10);
	if(i2cs_tx_byte(addr&0xff)==0)
	{
		i2cs_stop();
		return;
	}
	i2cs_start();
	delay(10);
	if(i2cs_tx_byte((devAddr7<<1)+1)==0)
	{
		i2cs_stop();
		return;
	}
	for(i=0;i<(size-1);i++)
    {
		*buf++=i2cs_rx_byte(1);
	}
	*buf++=i2cs_rx_byte(0);
	SDA0_SetOutput();
	i2cs_stop();
}

void i2cs_drv_init(void)
{
#if BLE_PLATFORM_BK3633   //BK3633
//SCL 0X02
//SDA 0X03
    gpio_config(SCLK,OUTPUT,PULL_HIGH);
    gpio_config(SDAT,OUTPUT,PULL_HIGH);
#elif BLE_PLATFORM_FR801X   //FR8018
//SDA PD1
//SCL PD0
    pmu_set_pin_to_PMU(GPIO_PORT_D, CO_BIT(GPIO_BIT_0));
    pmu_set_port_mux(GPIO_PORT_D, GPIO_BIT_0, PMU_PORT_MUX_GPIO);
    pmu_set_pin_pull(GPIO_PORT_D, CO_BIT(GPIO_BIT_0), true);
    pmu_set_pin_dir(GPIO_PORT_D, CO_BIT(GPIO_BIT_0), GPIO_DIR_OUT);
    pmu_set_gpio_value(GPIO_PORT_D, CO_BIT(GPIO_BIT_0), 1);
    
    
    pmu_set_pin_to_PMU(GPIO_PORT_D, CO_BIT(GPIO_BIT_1));
    pmu_set_port_mux(GPIO_PORT_D, GPIO_BIT_1, PMU_PORT_MUX_GPIO);
    pmu_set_pin_dir(GPIO_PORT_D, CO_BIT(GPIO_BIT_1), GPIO_DIR_OUT);
    pmu_set_pin_pull(GPIO_PORT_D, CO_BIT(GPIO_BIT_1), true);
    pmu_set_gpio_value(GPIO_PORT_D, CO_BIT(GPIO_BIT_1), 1);
#elif BLE_PLATFORM_GR551X
//SCL M3 APP_IO_TYPE_MSIO, APP_IO_PIN_3, 0)
//SDA M4 APP_IO_TYPE_MSIO, APP_IO_PIN_4, 1)

    app_io_init_t io_init_param = {
        .pin = APP_IO_PIN_3,
        .mux = APP_IO_MUX_7,
        .mode = APP_IO_MODE_OUT_PUT,
        .pull = APP_IO_NOPULL,
    };

    io_init_param.pin = APP_IO_PIN_3;
    app_io_init(APP_IO_TYPE_MSIO, &io_init_param);
    app_io_write_pin(APP_IO_TYPE_MSIO, APP_IO_PIN_3, 1);

    io_init_param.pin = APP_IO_PIN_4;
    app_io_init(APP_IO_TYPE_MSIO, &io_init_param);
    app_io_write_pin(APP_IO_TYPE_MSIO, APP_IO_PIN_4, 1);
#endif
}

#endif
