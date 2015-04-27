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
	public Timestep(int source, int target, int couplingPeriod,
			String couplingOperation, int sourceTimeLag, int targetTimeLag) {
		this.source = source;
		this.target = target;
		this.couplingPeriod = couplingPeriod;
		this.couplingOperation = CouplingOperation
				.objectFromString(couplingOperation);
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
	
	/**
	 * @return the source
	 */
	public int getSource() {
		return source;
	}
	/**
	 * @return the target
	 */
	public int getTarget() {
		return target;
	}
	/**
	 * @return the couplingPeriod
	 */
	public int getCouplingPeriod() {
		return couplingPeriod;
	}
	/**
	 * @return the couplingOperation
	 */
	public CouplingOperation getCouplingOperation() {
		return couplingOperation;
	}
	/**
	 * @return the source timelag
	 */
	public int getSourceTimeLag() {
		return sourceTimeLag;
	}
	/**
	 * @return the target timelag
	 */
	public int getTargetTimeLag() {
		return targetTimeLag;
	}
	/**
	 * @param source the source to set
	 */
	public void setSource(int source) {
		this.source = source;
	}
	/**
	 * @param target the target to set
	 */
	public void setTarget(int target) {
		this.target = target;
	}
	/**
	 * @param couplingPeriod the couplingPeriod to set
	 */
	public void setCouplingPeriod(int couplingPeriod) {
		this.couplingPeriod = couplingPeriod;
	}
	/**
	 * @param couplingOperation the couplingOperation to set
	 */
	public void setCouplingOperation(String couplingOperation) {
		this.couplingOperation = CouplingOperation
				.objectFromString(couplingOperation);
	}
	/**
	 * @param sourceTimeLag the source timelag to set
	 */
	public void setSourceTimeLag(int SourceTimeLag) {
		this.sourceTimeLag = sourceTimeLag;
	}
	
	/**
	 * @param targetTimeLag the target timelag to set
	 */
	public void setTargetTimeLag(int TargetTimeLag) {

		this.targetTimeLag = TargetTimeLag;
	}
	
	/* (non-Javadoc)
	 * @see java.lang.Object#hashCode()
	 */
	@Override
	public int hashCode() {
		final int prime = 31;
		int result = 1;
		result = prime
				* result
				+ ((couplingOperation == null) ? 0 : couplingOperation
						.hashCode());
		result = prime * result + couplingPeriod;
		result = prime * result + sourceTimeLag;
		result = prime * result + targetTimeLag;
		result = prime * result + source;
		result = prime * result + target;
		return result;
	}
	/* (non-Javadoc)
	 * @see java.lang.Object#equals(java.lang.Object)
	 */
	@Override
	public boolean equals(Object obj) {
		if (this == obj) {
			return true;
		}
		if (obj == null) {
			return false;
		}
		if (!(obj instanceof Timestep)) {
			return false;
		}
		Timestep other = (Timestep) obj;
		if (couplingOperation != other.couplingOperation) {
			return false;
		}
		if (couplingPeriod != other.couplingPeriod) {
			return false;
		}
		if (sourceTimeLag != other.sourceTimeLag) {
			return false;
		}
		if (targetTimeLag != other.targetTimeLag) {
			return false;
		}
		if (source != other.source) {
			return false;
		}
		if (target != other.target) {
			return false;
		}
		return true;
	}
}
