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
			writeInterfaceDotC();
			writeInterfaceDotH();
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
	
	private void writeInterfaceDotC()
	{
		StringBuffer text = new StringBuffer();
		String driverName = getString("driver");
		File file = new File( driverName + "Interface.c" );
		
		writeHeader(text, "Interface.c");
		
		Iterator keys = strings.keySet().iterator();
		while(keys.hasNext())
		{
			String key = (String)keys.next();
			String value = (String)strings.get(key);
			
			text.append("const String " + key + " = \"" + value + "\";\n");
		}
		
		text.append("\n");
		text.append("ErrorCode driverInit(Driver drv)\n");
		text.append("{\n");
		text.append("\tErrorCode err = ErrorNoError;\n\n");
		text.append("\terr = " + driverName + "Detect(drv)\n");
		text.append("\tif(err == ErrorNoError)\n");
		text.append("\t{\n");
		
		reserveResources(text, "irqs");
		reserveResources(text, "ports");
		reserveResources(text, "memory");
		
		text.append("\t}\n");
		text.append("\treturn err\n");
		text.append("}\n\n");
		
		text.append("ErrorCode driverFinal(Driver drv);\n");
		text.append("{\n");
		text.append("\tErrorCode err = ErrorNoError;\n\n");
		text.append("\terr = " + driverName + "Final(drv)\n\n");
		text.append("\treturn err\n");
		text.append("}\n");
		
		try
		{
			TextFile.write(file, text.toString());
		}
		catch( Exception e )
		{
			System.out.println("Couldn't write interface code " + e.toString());
		}
	}
	
	private void writeInterfaceDotH()
	{
		StringBuffer text = new StringBuffer();
		File file = new File( getString("driver") + "Interface.h" );
		
		/**
		* @defgroup list list.h: linked list routines
		* @ingroup core
		*
		* Defines interfaces for working with lists of data
		
		/** @{ */
		
		writeHeader(text, "Interface.h");

		text.append("#include <errorCodes.h>\n");
		text.append("#include <driver.h>\n");
		text.append("#include <types.h>\n\n");
		
		text.append("ErrorCode driverInit(Driver drv);\n");
		text.append("ErrorCode driverFinal(Driver drv);\n");
		
		try
		{
			TextFile.write(file, text.toString());
		}
		catch( Exception e )
		{
			System.out.println("Couldn't write interface header " + e.toString());
		}
	}
	
	private void writeHeader(StringBuffer text, String fname)
	{
		text.append("/* ndk - [ " + getString("driver") + fname + " ] \n");
		text.append(" * \n");
		text.append(" * The interface for the " + getString("driver") + " driver\n");
		text.append(" * Automatically generated.  Do not edit!\n" );
		text.append(" * \n");
		text.append(" * (c) 2005 " + getString("author") + "\n");
		text.append(" * \n");
		text.append(" * For more information on ndk and device drivers, please visit\n");
		text.append(" * www.neuraldk.org\n");
		text.append(" */\n\n");
	}
	
	private void reserveResources(StringBuffer text, String resource)
	{
		Vector list = (Vector)groupings.get(resource);
		
		if(list != null)
		{
			Iterator it = list.iterator();
			while(it.hasNext())
			{
				IntegerGroup ig = (IntegerGroup)it.next();
				
				text.append("\t\tif(!err) err = ");
				if(ig.isRange())
				{
					text.append("driverReserve" + capitalizedResource(resource) + "Range(" + 
							ig.getLow() + ", " + ig.getHigh() + ");\n");
				}
				else
				{
					text.append("driverReserve" + capitalizedResource(resource) + "(" + 
							ig.getLow() + ");\n");
				}
			}
		}
	}
	
	/* Returns a singular (not plural) resource name with only the first 
	 * first character capitalized
	 */
	private String capitalizedResource(String str)
	{
		String firstCap = str.substring(0,1).toUpperCase() + str.substring(1).toLowerCase();
		
		if(firstCap.charAt(firstCap.length()-1) == 's')
		{
			firstCap = firstCap.substring(0, firstCap.length()-1);
		}
		
		//System.out.println("cap " + firstCap);
		return firstCap;
	}

}
