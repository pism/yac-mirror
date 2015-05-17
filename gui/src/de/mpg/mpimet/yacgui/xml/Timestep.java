package de.mpg.mpimet.yacgui.xml;

import de.mpg.mpimet.yacgui.utils.Default;

public class Timestep {
	
	private int source;	
	private int target;	
	private int couplingPeriod;	
	private CouplingOperation couplingOperation;	
	private int sourceTimeLag;
	private int targetTimeLag;
	
	/**
	 * Timestep which can be used as default for future user actions
	 */
	private static Timestep userDefaultTimestep;
	
	/**
	 * @param source
	 * @param target
	 * @param couplingPeriod
	 * @param couplingOperation
	 * @param sourceTimeLag
	 * @param targetTimeLag
	 */
	public Timestep(int source, int target, int couplingPeriod, String couplingOperation,
			int sourceTimeLag, int targetTimeLag) {
		this.source = source;
		this.target = target;
		this.couplingPeriod = couplingPeriod;
		this.couplingOperation = CouplingOperation.objectFromString(couplingOperation);
		this.sourceTimeLag = sourceTimeLag;
		this.targetTimeLag = targetTimeLag;
	}
	
	/**
	 * Copy constructor
	 * 
	 * @param donor
	 */
	public Timestep(Timestep donor) {
		this(donor.source, donor.target, donor.couplingPeriod, new String(donor.couplingOperation.toString()),
				donor.sourceTimeLag, donor.targetTimeLag);
	}
	
	public int getSource() {
		return source;
	}
	
	public int getTarget() {
		return target;
	}
	
	public int getCouplingPeriod() {
		return couplingPeriod;
	}
	
	public CouplingOperation getCouplingOperation() {
		return couplingOperation;
	}
	
	public int getSourceTimeLag() {
		return sourceTimeLag;
	}

	public int getTargetTimeLag() {
		return targetTimeLag;
	}
	
	public void setSource(int source) {
		this.source = source;
	}

	public void setTarget(int target) {
		this.target = target;
	}
	
	public void setCouplingPeriod(int couplingPeriod) {
		this.couplingPeriod = couplingPeriod;
	}
	
	public void setCouplingOperation(String couplingOperation) {
		this.couplingOperation = CouplingOperation.objectFromString(couplingOperation);
	}
	
	public void setSourceTimeLag(int sourceTimeLag) {
		this.sourceTimeLag = sourceTimeLag;
	}
	
	public void setTargetTimeLag(int targetTimeLag) {
		this.targetTimeLag = targetTimeLag;
	}

	/* (non-Javadoc)
	 * @see java.lang.Object#hashCode()
	 */
	@Override
	public int hashCode() {
		final int prime = 31;
		int result = 1;
		result = prime * result + ((couplingOperation == null) ? 0 : couplingOperation.hashCode());
		result = prime * result + couplingPeriod;
		result = prime * result + source;
		result = prime * result + sourceTimeLag;
		result = prime * result + target;
		result = prime * result + targetTimeLag;
		return result;
	}

	/* (non-Javadoc)
	 * @see java.lang.Object#equals(java.lang.Object)
	 */
	@Override
	public boolean equals(Object obj) {
		if (this == obj)
			return true;
		if (obj == null)
			return false;
		if (getClass() != obj.getClass())
			return false;
		Timestep other = (Timestep) obj;
		if (couplingOperation != other.couplingOperation)
			return false;
		if (couplingPeriod != other.couplingPeriod)
			return false;
		if (source != other.source)
			return false;
		if (sourceTimeLag != other.sourceTimeLag)
			return false;
		if (target != other.target)
			return false;
		if (targetTimeLag != other.targetTimeLag)
			return false;
		return true;
	}

	/* (non-Javadoc)
	 * @see java.lang.Object#toString()
	 */
	@Override
	public String toString() {
		return "Timestep [source=" + source + ", target=" + target
				+ ", couplingPeriod=" + couplingPeriod + ", couplingOperation="
				+ couplingOperation + ", sourceTimeLag=" + sourceTimeLag
				+ ", targetTimeLag=" + targetTimeLag + "]";
	}
	
	/**
	 * Checks whether the user stored a default timestep. To access the default timestep, programmer
	 * should use {@link Timestep#getDefault()} method.
	 * 
	 * @return the userDefaultTimestep
	 */
	public static boolean hasUserDefaultTimestep() {
		return userDefaultTimestep != null;
	}

	/**
	 * Copies the timestep and stores it as user default
	 * 
	 * @param timestep userDefaultTimestep to set
	 */
	public static void setUserDefaultTimestep(Timestep timestep) {
		Timestep.userDefaultTimestep = timestep == null ? null : new Timestep(timestep);
	}
	
	/**
	 * Returns default Timestep. The user defined default timestep has privilege
	 */
	public static Timestep getDefault() {
		if (userDefaultTimestep != null) {
			return new Timestep(userDefaultTimestep);
		} else {
			return new Timestep(Default.TIMESTEP_SOURCE, Default.TIMESTEP_TARGET,
					Default.COUPLING_PERIOD, Default.COUPLING_OPERATION.toString(), 
					Default.SOURCE_TIMELAG, Default.TARGET_TIMELAG);
		}
	}
}
