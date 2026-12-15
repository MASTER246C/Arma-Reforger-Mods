class CH_StructuredLog
{
	static void Info(string subsystem, string eventName, string fields = "")
	{
		Write(LogLevel.NORMAL, subsystem, eventName, fields);
	}

	static void Warning(string subsystem, string eventName, string fields = "")
	{
		Write(LogLevel.WARNING, subsystem, eventName, fields);
	}

	static void Error(string subsystem, string eventName, string fields = "")
	{
		Write(LogLevel.ERROR, subsystem, eventName, fields);
	}

	protected static void Write(LogLevel level, string subsystem, string eventName, string fields)
	{
		string line = string.Format("CH_EVENT subsystem=%1 event=%2 phase=%3 version=%4", subsystem, eventName, CH_BuildInfo.PHASE, CH_BuildInfo.VERSION);
		if (!fields.IsEmpty())
			line = line + " " + fields;

		Print(line, level);
	}
}

