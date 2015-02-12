package de.mpg.mpimet.yacgui.utils;

/**
 * Exception for XML DOM parsing and Schema parsing in XmlDomHandler.
 */
public class XmlDomHandlerException extends Exception {
	
	private static final long serialVersionUID = -4692450217308183680L;

	public XmlDomHandlerException(String message) {
        super(message);
    }
	
    public XmlDomHandlerException(String message, Throwable throwable) {
        super(message, throwable);
    }
}
