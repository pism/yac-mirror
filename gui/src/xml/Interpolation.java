package xml;

import java.util.List;

public class Interpolation {
	
	private String method;
	// [0] = "parameterName", [1] = "parameterValue"
	private List<String[]> parameters;
	
	public Interpolation(String method, List<String[]> parameters) {
		this.method = method;
		this.parameters = parameters;
	}
	
	public String getMethod() {
		return method;
	}
	
	public List<String[]> getParameters() {
		return parameters;
	}
	
	public void setMethod(String method) {
		this.method = method;
	}
	
	public void setParameters(List<String[]> parameters) {
		this.parameters = parameters;
	}
	
	@Override
	public String toString() {
		String toString = "[Interpolation method='" + method 
				+ "', parameters='" + parameters + "']";
		return toString;
	}
}
