#include <driver.h>

#include "serialInterface.h"

ErrorCode serialDetect(Driver drv)
{
	printf("serialDetect()\n");
	return ErrorNoError;
}

ErrorCode serialFinal(Driver drv)
{
	printf("serialFinal()\n");
	return ErrorNoError;
}

DriverVariable driverSerialRoot(Driver drv, DriverVariable vars[])
{
	DriverVariable ret;
	
	printf("driverSerialRoot()\n");
	
	return ret;
}

DriverVariable driverSerialGet(Driver drv, DriverVariable vars[])
{
	DriverVariable ret;
	
	printf("driverSerialGet()\n");
	
	return ret;
}

DriverVariable driverSerialPut(Driver drv, DriverVariable vars[])
{
	DriverVariable ret;
	
	printf("driverSerialPut()\n");
	
	return ret;
}

DriverVariable driverSerialRead(Driver drv, DriverVariable vars[])
{
	DriverVariable ret;
	
	printf("driverSerialRead()\n");
	
	return ret;
}

DriverVariable driverSerialWrite(Driver drv, DriverVariable vars[])
{
	DriverVariable ret;
	
	printf("driverSerialWrite()\n");
	
	return ret;
}

DriverVariable driverSerialGetBaud(Driver drv, DriverVariable vars[])
{
	DriverVariable ret;
	
	printf("driverSerialGetBaud()\n");
	
	return ret;
}

DriverVariable driverSerialSetBaud(Driver drv, DriverVariable vars[])
{
	DriverVariable ret;
	
	printf("driverSerialSetBaud()\n");
	
	return ret;
}

DriverVariable driverSerialGetDataBits(Driver drv, DriverVariable vars[])
{
	DriverVariable ret;
	
	printf("driverSerialGetDataBits()\n");
	
	return ret;
}

DriverVariable driverSerialSetDataBits(Driver drv, DriverVariable vars[])
{
	DriverVariable ret;
	
	printf("driverSerialSetDataBits()\n");
	
	return ret;
}

DriverVariable driverSerialGetStopBits(Driver drv, DriverVariable vars[])
{
	DriverVariable ret;
	
	printf("driverSerialGetStopBits()\n");
	
	return ret;
}

DriverVariable driverSerialSetStopBits(Driver drv, DriverVariable vars[])
{
	DriverVariable ret;
	
	printf("driverSerialSetStopBits()\n");
	
	return ret;
}

DriverVariable driverSerialGetParity(Driver drv, DriverVariable vars[])
{
	DriverVariable ret;
	
	printf("driverSerialGetParity()\n");
	
	return ret;
}

DriverVariable driverSerialSetParity(Driver drv, DriverVariable vars[])
{
	DriverVariable ret;
	
	printf("driverSerialSetParity()\n");
	
	return ret;
}
