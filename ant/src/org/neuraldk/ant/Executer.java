package org.neuraldk.ant;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.taskdefs.ExecTask;

public class Executer extends org.apache.tools.ant.taskdefs.ExecTask
{
	public String getCommandLine()
	{
		return cmdl.toString();
	}
}