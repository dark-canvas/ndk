package org.neuraldk.ant;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Task;
import java.io.*;

public class Propify extends Task
{
   private static final String propFilename = "build.properties";
   public void execute()
   {
      String destDir = getProject().getProperty("path.generated");
      String propDir = getProject().getProperty("path.props");
      StringBuffer buffer = new StringBuffer();

      generatePropHeader(propDir + "/" + propFilename, buffer);
      generatePropHeader(propDir + "/" + getProject().getProperty("platform.architecture") + "/" + propFilename, buffer);

      writePropHeader(destDir + "/properties.h", buffer);
   }

   protected void generatePropHeader(String propFile, StringBuffer buffer)
   {
      BufferedReader input = null;
      String line;

      try
      {
         input = new BufferedReader( new FileReader( new File( propFile ) ) );
         while (( line = input.readLine()) != null)
         {
            // transform the line (rembering that replaceAll accepts a regex, where .
            // represents any character, therefore \. must be used to change a period
            line = line.replaceAll("\\.", "_");
            line = line.replaceAll("=", " ");
            line = "#define BuildProp_" + line;

            buffer.append(line);
            buffer.append(System.getProperty("line.separator"));
         }
      }
      catch (Exception e)
      {
         e.printStackTrace();
      }
      finally
      {
         try
         {
            if (input != null)
            {
               input.close();
            }
         }
         catch (IOException ex)
         {
            ex.printStackTrace();
         }
      }
   }

   void writePropHeader(String filename, StringBuffer buffer)
   {
      Writer output = null;
      try
      {
         output = new BufferedWriter( new FileWriter( new File( filename ) ) );
         output.write( buffer.toString() );
      }
      catch( Exception e )
      {
         e.printStackTrace();
      }
      finally
      {
         if (output != null)
         {
            try
            {
               output.close();
            }
            catch( Exception e )
            {
               e.printStackTrace();
            }
         }
      }
   }
}