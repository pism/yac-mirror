package util;

import xml.Dates;
import xml.TimestepUnit;

public class Default {

	private static final String DATE_START = "2008-03-09 16:05:07Z";
	private static final String DATE_END = "2008-03-10 16:05:07Z";
	
	public static final Dates DATES = new Dates(DATE_START, DATE_END);
	
	public static final TimestepUnit TIMESTEP_UNIT = TimestepUnit.SECOND;
	
}
