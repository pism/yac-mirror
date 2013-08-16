package xml;

public class Timestep {
	
	private int source;	
	private int target;	
	private int couplingPeriod;	
	private CouplingOperation couplingOperation;	
	private int lag;
	
	/**
	 * @param source
	 * @param target
	 * @param couplingPeriod
	 * @param couplingOperation
	 * @param lag
	 */
	public Timestep(int source, int target, int couplingPeriod,
			String couplingOperation, int lag) {
		this.source = source;
		this.target = target;
		this.couplingPeriod = couplingPeriod;
		this.couplingOperation = CouplingOperation
				.objectFromString(couplingOperation);
		this.lag = lag;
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
	 * @return the lag
	 */
	public int getLag() {
		return lag;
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
	 * @param lag the lag to set
	 */
	public void setLag(int lag) {
		this.lag = lag;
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
		result = prime * result + lag;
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
		if (lag != other.lag) {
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
