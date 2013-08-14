package xml;

import java.util.List;

import xml.Interpolation.AbstractInterpolation;


public class TransientCouple {
	
	/** ID referencing same Transient on both sides */
	private int transientId;
	
	/** sourceComponentRef component: {1,2} */
	private int sourceComponentRef;
	
	/** targetComponentRef component: {1,2} */
	private int targetComponentRef;
	
	/** ID referencing TransientGridRef on sourceComponentRef side */
	private int sourceTransientGridRefId;
	
	/** ID referencing TransientGridRef on targetComponentRef side */
	private int targetTransientGridRefId;
	
	/** time step */
	private Timestep timestep;
	
	/** first or second component: {1,2} */
	private int interpolationDoneBy;
	
	/** Interpolation sequence */
	private List<AbstractInterpolation> interpolations;
	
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
	 * @param sourceComponentRef sourceComponentRef component, can be 1 or 2, otherwise an IllegalArgumentException is thrown
	 * @param sourceTransientGridRefId ID referencing TransientGridRef on sourceComponentRef side
	 * @param targetTransientGridRefId ID referencing TransientGridRef on targetComponentRef side
	 * @param timestep time step
	 * @param interpolationDoneBy first or second component, can be 1 or 2, otherwise an IllegalArgumentException is thrown
	 * @param interpolations Interpolation sequence
	 * @param maskValue mask value (optional, can be null)
	 * @param debugOutputDoneBy output done by sourceComponentRef or targetComponentRef
	 * @param debugOutputBeforeInterpolation debug output done before interpolation (optional, can be null)
	 * @param enforceWriteRestart enforce write restart
	 */
	public TransientCouple(int transientId, int sourceComponentRef,
			int sourceTransientGridRefId, int targetTransienGridtRefId,
			Timestep timestep, int interpolationDoneBy,
			List<AbstractInterpolation> interpolations, Double maskValue,
			DebugMode debugMode, boolean enforceWriteRestart) {
		
		this.transientId = transientId;
		if (sourceComponentRef == 1) {
			this.sourceComponentRef = 1;
			this.targetComponentRef = 2;
		} else if (sourceComponentRef == 2) {
			this.sourceComponentRef = 2;
			this.targetComponentRef = 1;
		} else {
			throw new IllegalArgumentException("sourceComponentRef must be 1 or 2");
		}
		this.sourceTransientGridRefId = sourceTransientGridRefId;
		this.targetTransientGridRefId = targetTransienGridtRefId;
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

	public int getSourceComponentRef() {
		return sourceComponentRef;
	}

	public int getTargetComponentRef() {
		return targetComponentRef;
	}
	
	public int getSourceTransientGridRefId() {
		return sourceTransientGridRefId;
	}
	
	public int getTargetTransientGridRefIf() {
		return targetTransientGridRefId;
	}
	
	public Timestep getTimestep() {
		return timestep;
	}

	public int getInterpolationDoneBy() {
		return interpolationDoneBy;
	}

	public List<AbstractInterpolation> getInterpolations() {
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
