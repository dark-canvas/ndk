package org.neuraldk.ddfc;
import java.util.*;

class DriverItem
{
	int numParams;
	Vector paramTypes;
	String functionName;
	
	public DriverItem(int numParams, Vector paramTypes, String functionName)
	{
		this.numParams = numParams;
		this.paramTypes = paramTypes;
		this.functionName = functionName;
	}
	
	public int getNumParams()
	{
		return numParams;
	}
	
	public String getParamType(int paramNum)
	{
		return (String)paramTypes.get(paramNum);
	}
	
	public String getFunctionHandler()
	{
		return functionName;
	}
}