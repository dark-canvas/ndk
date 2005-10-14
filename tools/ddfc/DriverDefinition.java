package org.neuraldk.ddfc;
import java.util.*;
import java.io.File;

public class DriverDefinition
{
	boolean compiled = false;
	IntegerGroup irqs, memory, ports;
	Vector root;
	Hashtable sectionHandlers;
	TokenIterator tokIt;
	String ddfContents;
	
	public DriverDefinition(String fName)
	{
		sectionHandlers = new Hashtable();
		sectionHandlers.put("irqs", new IrqHandler());
		sectionHandlers.put("ports", new PortHandler());
		sectionHandlers.put("memory", new MemoryHandler());
		sectionHandlers.put("hierarchy", new HierarchyHandler());
		
		try
		{
			ddfContents = TextFile.read(new File(fName));
			System.out.println(ddfContents);
		}
		catch(Exception e)
		{
			System.out.println("Couldn't open file -> " + e);
		}
		tokIt = new TokenIterator(ddfContents);
	}
	
	public void compile()
	{
		while(tokIt.hasNext())
		{
			String token = (String)(tokIt.next()).toString();
			System.out.println(token);
		}
		
		compiled = true;
	}
	
	public void write()
	{
		if(compiled)
		{
		}
	}
	
	public Iterator getTokenIterator()
	{
		return tokIt;
	}
}
