package util;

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