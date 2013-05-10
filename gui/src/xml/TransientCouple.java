package xml;

import java.util.List;

public class TransientCouple {
	
	/** ID referencing same Transient on both sides */
	private int transientId;
	
	/** source component: {1,2} */
	private int source;
	
	/** target component: {1,2} */
	private int target;
	
	/** ID referencing TransientRef on source side */
	private int sourceTransientRefId;
	
	/** ID referencing TransientRef on target side */
	private int targetTransientRefId;
	
	/** time step */
	private Timestep timestep;
	
	/** first or second component: {1,2} */
	private int interpolationDoneBy;
	
	/** Interpolation sequence */
	private List<Interpolation> interpolations;
	
	/** mask value (optional, can be null) */
	private Double maskValue;
	
	/** debug mode */
	private DebugMode debugMode;
	
	/** enforce write restart */
	private boolean enforceWriteRestart;
	
	/**
	 * Creates a new TransientCouple object with all member variables.
	 * 
	 * @param transientId ID referencing same Transient on both sides
	 * @param source source component, can be 1 or 2, otherwise an IllegalArgumentException is thrown
	 * @param sourceTransientRefId ID referencing TransientRef on source side
	 * @param targetTransientRefId ID referencing TransientRef on target side
	 * @param timestep time step
	 * @param interpolationDoneBy first or second component, can be 1 or 2, otherwise an IllegalArgumentException is thrown
	 * @param interpolations Interpolation sequence
	 * @param maskValue mask value (optional, can be null)
	 * @param debugOutputDoneBy output done by source or target
	 * @param debugOutputBeforeInterpolation debug output done before interpolation (optional, can be null)
	 * @param enforceWriteRestart enforce write restart
	 */
	public TransientCouple(int transientId, int source,
			int sourceTransientRefId, int targetTransientRefId,
			Timestep timestep, int interpolationDoneBy,
			List<Interpolation> interpolations, Double maskValue,
			DebugMode debugMode, boolean enforceWriteRestart) {
		
		this.transientId = transientId;
		if (source == 1) {
			this.source = 1;
			this.target = 2;
		} else if (source == 2) {
			this.source = 2;
			this.target = 1;
		} else {
			throw new IllegalArgumentException("source must be 1 or 2");
		}
		this.sourceTransientRefId = sourceTransientRefId;
		this.targetTransientRefId = targetTransientRefId;
		this.timestep = timestep;
		if (interpolationDoneBy == 1 || interpolationDoneBy == 2) {
			this.interpolationDoneBy = interpolationDoneBy;
		} else {
			throw new IllegalArgumentException("interpolationDoneBy must be 1 or 2");
		}		
		this.interpolations = interpolations;
		this.maskValue = maskValue;
		this.debugMode = debugMode;
		this.enforceWriteRestart = enforceWriteRestart;
	}

	public int getTransientId() {
		return transientId;
	}

	public int getSource() {
		return source;
	}

	public int getTarget() {
		return target;
	}
	
	public int getSourceTransientRefId() {
		return sourceTransientRefId;
	}
	
	public int getTargetTransientRefIf() {
		return targetTransientRefId;
	}
	
	public Timestep getTimestep() {
		return timestep;
	}

	public int getInterpolationDoneBy() {
		return interpolationDoneBy;
	}

	public List<Interpolation> getInterpolations() {
		return interpolations;
	}

	public Double getMaskValue() {
		return maskValue;
	}

	public DebugMode getDebugMode() {
		return debugMode;
	}

	public boolean isEnforceWriteRestart() {
		return enforceWriteRestart;
	}
	
}
