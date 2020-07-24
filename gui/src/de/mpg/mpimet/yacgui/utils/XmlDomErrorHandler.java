package de.mpg.mpimet.yacgui.utils;

import org.xml.sax.ErrorHandler;
import org.xml.sax.SAXException;
import org.xml.sax.SAXParseException;

/**
 * Copyright (c) 2013 Max-Planck-Institute for Meteorology, Hamburg.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 *   - Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 *
 *   - Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 *
 *   - Neither the name of Oracle or the names of its
 *     contributors may be used to endorse or promote products derived
 *     from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
 * IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/**
 * ErrorHandler implementation for XmlDomHandler.
 * 
 * Methods error(), fatalError(), warning() shouldn't normally be called by user.
 * 
 * Additional functionality is used for storing all errors messages and returning them later
 * 
 * @author Maxim Yastremsky
 */

public class XmlDomErrorHandler implements ErrorHandler {
	
	private static StringBuilder buffer = new StringBuilder();
	
	@Override
	public void error(SAXParseException exception) throws SAXException {
		storeMessage(exception.getMessage());
//		Logger.logInfo(exception.getMessage());
	}

	private String storeMessage(String message) {
		buffer.append(message).append("\n");
		return message;
	}

	@Override
	public void fatalError(SAXParseException exception) throws SAXException {
		storeMessage(exception.getMessage());
//		Logger.logInfo(exception.getMessage());
	}

	@Override
	public void warning(SAXParseException exception) throws SAXException {
		storeMessage(exception.getMessage());
//		Logger.logInfo(exception.getMessage());
	}
	
	public String getStoredErrorMessages() {
		String mes = buffer.toString();
		resetBuffer();
		return mes;
	}

	private void resetBuffer() {
		buffer.setLength(0); //deleting whole buffer's content
	}
} 