package de.mpg.mpimet.yacgui.utils;

import org.xml.sax.ErrorHandler;
import org.xml.sax.SAXException;
import org.xml.sax.SAXParseException;

public class ConsoleErrorHandler implements ErrorHandler {
	
	private static final String WARNING = "WARNING: ";
	private static final String ERROR = "ERROR: ";
	private static final String FATAL = "FATAL ERROR: ";
	private static final String INFO = "INFO: ";
	
	public static void error(String message) {
		System.err.println(ERROR + message);
	}
	
	public static void fatalError(String message) {
		System.err.println(FATAL + message);
	}
	
	public static void warning(String message) {
		System.err.println(WARNING + message);
	}
	
	public static void verbose(String message) {
		System.out.println(INFO + message);
	}
	
	public static void error(Exception exception) {
		System.err.println(ERROR + exception.getMessage());
	}
	
	public static void fatalError(Exception exception) {
		System.err.println(FATAL + exception.getMessage());
	}
	
	public static void warning(Exception exception) {
		System.err.println(WARNING + exception.getMessage());
	}
	
	public static void verbose(Exception exception) {
		System.err.println(INFO + exception.getMessage());
	}

	@Override
	public void error(SAXParseException exception) throws SAXException {
		System.err.println(ERROR + exception.getMessage());
	}

	@Override
	public void fatalError(SAXParseException exception) throws SAXException {
		System.err.println(FATAL + exception.getMessage());
	}

	@Override
	public void warning(SAXParseException exception) throws SAXException {
		System.err.println(WARNING + exception.getMessage());
	}
} 