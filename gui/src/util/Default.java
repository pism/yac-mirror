package util;

import xml.Calendar;
import xml.CouplingOperation;
import xml.Dates;
import xml.DebugMode;
import xml.Timestep;
import xml.TimestepUnit;

public class Default {

	private static final String DATE_START = "1850-01-01T00:00:00.000";
	private static final String DATE_END = "2100-01-01T00:00:00.000";
	private static final Calendar CALENDAR = Calendar.PROLEPTIC_GREGORIAN;	
	public static final Dates DATES = new Dates(DATE_START, DATE_END, CALENDAR);
	
	public static final TimestepUnit TIMESTEP_UNIT = TimestepUnit.SECOND;
	
	public static final int SOURCE = 10;
	public static final int TARGET = 10;
	public static final int COUPLING_PERIOD = 60;
	public static final CouplingOperation COUPLING_OPERATION = CouplingOperation.NONE;
	public static final int LAG = 60;	
	public static final Timestep TIMESTEP = new Timestep(SOURCE, TARGET,
			COUPLING_PERIOD, COUPLING_OPERATION.toString(), LAG);
	
	public static final int INTERPOLATION_DONE_BY = 1;
	
	public static final Double MASK_VALUE = null;
	
	public static final boolean AT_SOURCE_BEFORE_INTERPOLATION = false;
	public static final boolean AT_SOURCE_AFTER_INTERPOLATION = false;
	public static final boolean AT_TARGET = false;	
	public static final DebugMode DEBUG_MODE = new DebugMode(
			AT_SOURCE_BEFORE_INTERPOLATION, AT_SOURCE_AFTER_INTERPOLATION,
			AT_TARGET);
	
	public static final boolean ENFORCE_WRITE_RESTART = false;
	
}
