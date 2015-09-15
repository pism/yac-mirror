/**
 * 
 */
package de.mpg.mpimet.yacgui.xml;

public enum TimestepUnit {

	SECOND("second"),
	MINUTE("minute"),
	HOUR("hour"),
	DAY("day"),
	MONTH("month"),
	YEAR("year"),
	MILLISECOND("millisecond"),
	ISO_FORMAT("ISO_format"),
	STRING("string");
	
	private final String name;
	
	private TimestepUnit(String s) {
        name = s;
    }
	
	public boolean equalsName(String otherName) {
		return (otherName == null) ? false : name.equals(otherName);
	}
	
	public static TimestepUnit objectFromString(String name) {
		if (name == null) return null;
		if (name.equals(SECOND.name)) return SECOND;
		else if (name.equals(MINUTE.name)) return MINUTE;
		else if (name.equals(HOUR.name)) return HOUR;
		else if (name.equals(DAY.name)) return DAY;
		else if (name.equals(MONTH.name)) return MONTH;
		else if (name.equals(YEAR.name)) return YEAR;
		else if (name.equals(MILLISECOND.name)) return MILLISECOND;
		else if (name.equals(ISO_FORMAT.name)) return ISO_FORMAT;
		else if (name.equals(STRING.name)) return STRING;
		return null;
	}
	
	/**
	 * @return String representation of TimestepUnit, e.g. "second".
	 */
	@Override
	public String toString() {
		return name;
	}
}
