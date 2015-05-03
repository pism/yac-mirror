package de.mpg.mpimet.yacgui.xml;

public class Timestep {
	
	private int source;	
	private int target;	
	private int couplingPeriod;	
	private CouplingOperation couplingOperation;	
	private int sourceTimeLag;
	private int targetTimeLag;
	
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
	 * Returns default Timestep with the following values:<br>
	 * source: <b>10</b><br>
	 * target: <b>10</b><br>
	 * couplingPeriod: <b>60</b><br>
	 * couplingOperation: <b>accumulate</b><br>
	 * sourceTimeLag: <b>0</b><br>
	 * targetTimeLag: <b>0</b><br>
	 * 
	 * @return Timestep with default values.
	 */
	public static Timestep getDefault() {
		return new Timestep(10, 10, 60, "accumulate", 0, 0);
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
}
