package org.neuraldk.ddfc;
import java.util.*;

class DriverItem
{
	int numParams;
	Vector paramTypes;
	String name;
	String type;
	String getFunction, setFunction;	// for parameters
	String handlerFunction;			// for functions
	Vector subItems;
	
	public DriverItem( String functionName, Vector parameterTypes, String returnType)
	{
		name = functionName;
		paramTypes = parameterTypes;
		type = returnType;
		
		System.out.println(this);
	}
	
	public DriverItem( String paramName, String paramType )
	{
		name = paramName;
		type = paramType;
	}
	
	public void setGetFunction(String getFunction)
	{
		this.getFunction = getFunction;
	}
	
	public void setSetFunction(String getFunction)
	{
		this.setFunction = setFunction;
	}
	
	public void setHandlerFunction( String function )
	{
		handlerFunction = function;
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
		return handlerFunction;
	}
	
	public Vector getSubItems()
	{
		/* only create the vector when we actually need it */
		subItems = new Vector();
		return subItems;
	}
	
	public String toString()
	{
		return name + " ( " + paramTypes + " ): " + type;
	}
}