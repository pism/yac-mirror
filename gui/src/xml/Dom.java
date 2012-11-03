package xml;

public class Dom {

	public static final String COUPLING = "coupling";
	public static final String COMPONENT = "component";
	public static final String ID = "id";
	public static final String NAME = "name";
	public static final String MODEL = "model";
	public static final String SIMULATED = "simulated";
	public static final String TIMESTEP = "timestep";
	public static final String TRANSIENT = "transient";
	public static final String TRANSIENT_STANDARD_NAME = "transient_standard_name";
	public static final String GRID = "grid";
	
	public class Attribute {
		public static final String UNIT = "unit";
	}
	
	public class Default {
		public static final String TIMESTEP = "10";
		public static final String TIMESTEP_ATTR_UNIT = "nbr_secs";
	}

}
