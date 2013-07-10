package xml;

import java.util.List;

public class TransientCouple {
	
	/** ID referencing same Transient on both sides */
	private int transientId;
	
	/** sourceComponent component: {1,2} */
	private int sourceComponent;
	
	/** targetComponent component: {1,2} */
	private int targetComponent;
	
	/** ID referencing TransientGridRef on sourceComponent side */
	private int sourceTransientGridRefId;
	
	/** ID referencing TransientGridRef on targetComponent side */
	private int targetGridTransientRefId;
	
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
	 * @param sourceComponent sourceComponent component, can be 1 or 2, otherwise an IllegalArgumentException is thrown
	 * @param sourceTransientGridRefId ID referencing TransientGridRef on sourceComponent side
	 * @param targetGridTransientRefId ID referencing TransientGridRef on targetComponent side
	 * @param timestep time step
	 * @param interpolationDoneBy first or second component, can be 1 or 2, otherwise an IllegalArgumentException is thrown
	 * @param interpolations Interpolation sequence
	 * @param maskValue mask value (optional, can be null)
	 * @param debugOutputDoneBy output done by sourceComponent or targetComponent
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
			this.sourceComponent = 1;
			this.targetComponent = 2;
		} else if (source == 2) {
			this.sourceComponent = 2;
			this.targetComponent = 1;
		} else {
			throw new IllegalArgumentException("sourceComponent must be 1 or 2");
		}
		this.sourceTransientGridRefId = sourceTransientRefId;
		this.targetGridTransientRefId = targetTransientRefId;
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
		return sourceComponent;
	}

	public int getTarget() {
		return targetComponent;
	}
	
	public int getSourceTransientRefId() {
		return sourceTransientGridRefId;
	}
	
	public int getTargetTransientRefIf() {
		return targetGridTransientRefId;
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
