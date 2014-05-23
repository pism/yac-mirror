/**
 * 
 */
package xml;

/**
 * @author teresa
 *
 */
public enum TimestepUnit {

	SECOND("second"),
	MINUTE("minute"),
	HOUR("hour"),
	DAY("day"),
	MONTH("month"),
	YEAR("year"),
	MILLISECOND("millisecond");
	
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
		return null;
	}
	
	public static TimestepUnit[] toArray() {
		return new TimestepUnit[] { SECOND, MINUTE, HOUR, DAY, MONTH, YEAR, MILLISECOND };
	}
	
	/**
	 * @return String representation of TimestepUnit, e.g. "second".
	 */
	@Override
	public String toString() {
		return name;
	}
}
