package org.neuraldk.ddfc;
import java.util.*;
import java.io.File;

public class DriverDefinition
{
	boolean compiled = false;
	IntegerGroup irqs, memory, ports;
	Vector root;
	Hashtable sectionHandlers, groupings, strings;
	TokenIterator tokIt;
	String ddfContents;
	
	public DriverDefinition(String fName)
	{
		strings = new Hashtable();
		groupings = new Hashtable();
		sectionHandlers = new Hashtable();
		sectionHandlers.put("driver", new SimpleStringHandler("driver"));
		sectionHandlers.put("namespace", new SimpleStringHandler("namespace"));
		sectionHandlers.put("description", new SimpleStringHandler("description"));
		sectionHandlers.put("author", new SimpleStringHandler("author"));
		sectionHandlers.put("copyright", new SimpleStringHandler("copyright"));
		sectionHandlers.put("irqs", new SimpleListHandler("irqs"));
		sectionHandlers.put("ports", new SimpleListHandler("ports"));
		sectionHandlers.put("memory", new SimpleListHandler("memory"));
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
		SectionHandler handler;
		
		while(tokIt.hasNext())
		{
			String token = (String)(tokIt.next()).toString();
			System.out.println(token);
			
			handler = (SectionHandler)sectionHandlers.get(token);
			if(handler != null)
			{
				System.out.println("Found section handler for: " + token);
				if(getExpected(":"))
				{
					handler.parse(this);
				}
			}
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
	
	public void setString(String name, String value)
	{
		System.out.println("Setting " + name + " to " + value );
		strings.put(name, value);
	}
	
	public String getString(String name)
	{
		return (String)strings.get(name);
	}
	
	public void addGrouping(String type, IntegerGroup values)
	{
		Vector group;
		
		group = (Vector)groupings.get(type);
		if(group == null)
		{
			group = new Vector();
			groupings.put(type, group);
		}
		
		System.out.println("Adding " + values + " group to " + type);
		group.add(values);
	}
	
	private boolean getExpected(String searchToken)
	{
		boolean gotExpected = false;
		if(tokIt.hasNext())
		{
			/* get the colon */
			String token = (String)(tokIt.next()).toString();
			if(!token.equals(searchToken))
			{
				System.out.println("Syntax error, looking for " + searchToken + 
				                   ", got " + token + " at line " + tokIt.getLineNum());
			}
			else
			{
				gotExpected = true;
			}
		}
		else
		{
			System.out.println("Unexpected end of file, looking for " + searchToken + " at line " + tokIt.getLineNum());
		}
		
		return gotExpected;
	}
}
