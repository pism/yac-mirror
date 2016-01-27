package de.mpg.mpimet.yacgui.xml;


/**
 * Class containing timelags parameters: value & type(integer/string).
 * 
 * @author Junpei Xu
 */
public class Timelag {
	
	private final String value;
	/**
	 * Type of timelag values.
	 * sometimes are String, others are integers
	 */
	private final boolean isLagTypeString;
	
	public Timelag(String s, boolean t) {
		value = s;
		isLagTypeString = t;
    }
	
	
	/**
	 * @return String representation of TimeLag, e.g. "2,${atm_lag}".
	 */
	@Override
	public String toString() {
		return value;
	}

	/**
	 * Checks if original data type is string
	 * whatever the original data type is integer or string, it will be formatted as strings 
	 * so isTimelagTyoeString is used to track the type 
	 * 
	 * @param toCompare
	 * @return
	 */
	public boolean isTimelagTypeString() {
		return isLagTypeString;
	}
	
	public String getTimeLagValue(){
		return value;
	}
}
