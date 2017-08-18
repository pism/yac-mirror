/**
 * 
 */
package de.mpg.mpimet.yacgui.xml;

public enum TimestepUnit {
	
	SECOND("second", Type.T_INTEGER),
	MINUTE("minute", Type.T_INTEGER),
	HOUR("hour", Type.T_INTEGER),
	DAY("day", Type.T_INTEGER),
	MONTH("month", Type.T_INTEGER),
	YEAR("year", Type.T_INTEGER),
	MILLISECOND("millisecond", Type.T_INTEGER),
	ISO_FORMAT("ISO_format", Type.T_STRING),
	STRING("string", Type.T_STRING);
	
	private final String name;
	
	/**
	 * Type of unit values.
	 * ISO_FORMAT, STRING are string values, others are integers
	 */
	private final int unitType;
	
	private static class Type {
        public static final int T_INTEGER = 1;
        public static final int T_STRING = 2;
    }
	
	private TimestepUnit(String s, int t) {
        name = s;
        unitType = t;
    }
	
	public static TimestepUnit fromString(String name) {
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

	/**
	 * Checks if current type is compatible with provided.
	 * Here compatibility means that values of current type can have another type.
	 * Example: integer values can be formatted as strings, but not vice versa.
	 * 
	 * @param toCompare
	 * @return true if time units are identical
	 */
	public boolean isTypeCompatibleWith(TimestepUnit toCompare) {
		return toCompare != null && 
				(unitType == Type.T_INTEGER && toCompare.unitType == Type.T_INTEGER ||
				unitType == Type.T_INTEGER && toCompare.unitType == Type.T_STRING ||
				unitType == Type.T_STRING && toCompare.unitType == Type.T_STRING);
	}
}
